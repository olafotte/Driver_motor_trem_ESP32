#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include "web_ui.h"

// ================= WI-FI ACCESS POINT =================
constexpr const char* AP_SSID = "Trem_ESP32";
constexpr const char* AP_PASS = ""; // Rede aberta p/ conectar rapido no celular
constexpr byte DNS_PORT       = 53;

DNSServer dnsServer;
WebServer server(80);

// ================= PINAGEM =================
// D13 (GPIO 13) -> Resistor -> Base do 2N2222 (aciona Motor 3V + Buzzer em paralelo)
constexpr uint8_t MOTOR_PWM_PIN  = 13;
// GPIO 2  -> LED azul da placa (mostra visualmente a potencia do PWM)
constexpr uint8_t LED_PIN        = 2;
// GPIO 26 -> Saida opcional APENAS para buzzer piezo passivo (<5 mA)
constexpr uint8_t BUZZER_AUX_PIN = 26;

// ================= CONFIGURACAO PWM =================
constexpr uint8_t  PWM_RES_BITS  = 8;  // 0 a 255
constexpr uint8_t  CH_MOTOR      = 0;  // Timer 0
constexpr uint8_t  CH_LED        = 1;  // Timer 0 (mesma frequencia do CH_MOTOR)
constexpr uint8_t  CH_BUZZER_AUX = 2;  // Timer 1
constexpr uint32_t KICKSTART_MS  = 45; // Pulso curto de 45 ms p/ vencer atrito estatico

// Estado global sincronizado entre Celular e Monitor Serial
uint8_t  currentSpeed     = 0;     // 0..100% na alavanca
uint8_t  effectivePercent = 0;     // 0..100% de PWM real enviado ao motor
uint32_t targetDutyValue  = 0;     // 0..255
uint32_t currentFreqHz    = 220;   // 150..8000 Hz
uint8_t  minDutyPercent   = 32;    // Compensacao de zona morta (1% na barra ja sai em 32% PWM real)
uint8_t  maxDutyPercent   = 78;    // 78% seguro p/ USB VIN (~3.0V apos quedas) | 95% p/ fonte 3V
bool     autoTrainMode    = false;
bool     autoNeedsInit    = true;
bool     vvvfSoundMode    = true;  // 220 Hz -> 1050 Hz conforme velocidade
bool     kickstartEnabled = true;

// Controle nao-bloqueante do Kickstart
bool     wasMotorStopped  = true;
bool     kickActive       = false;
uint32_t kickEndMs        = 0;
uint32_t hwMotorFreqHz    = 220;
uint32_t hwBuzzerFreqHz   = 220;

void setMotorHwFreq(uint32_t f) {
  if (f != hwMotorFreqHz) {
    hwMotorFreqHz = f;
    ledcChangeFrequency(CH_MOTOR, f, PWM_RES_BITS);
  }
}

void setBuzzerHwFreq(uint32_t f) {
  if (f != hwBuzzerFreqHz) {
    hwBuzzerFreqHz = f;
    ledcChangeFrequency(CH_BUZZER_AUX, f, PWM_RES_BITS);
  }
}

uint32_t calcVvvfFreq(uint8_t speedPercent) {
  // Comeca em 220 Hz p/ maior torque em baixa rotacao e sobe ate 1050 Hz
  return 220 + (static_cast<uint32_t>(speedPercent) * 830) / 100;
}

uint8_t calcEffectivePercent(uint8_t speedPercent) {
  if (speedPercent == 0) return 0;
  uint8_t lo = (minDutyPercent < maxDutyPercent) ? minDutyPercent : maxDutyPercent;
  return static_cast<uint8_t>(
      lo + (static_cast<uint32_t>(speedPercent - 1) * (maxDutyPercent - lo)) / 99);
}

void applyPwm(uint8_t speedPercent, uint32_t freqHz) {
  currentSpeed = (speedPercent > 100) ? 100 : speedPercent;
  freqHz = constrain(freqHz, 150, 8000);
  currentFreqHz = freqHz;

  effectivePercent = calcEffectivePercent(currentSpeed);
  targetDutyValue  = (static_cast<uint32_t>(effectivePercent) * 255) / 100;

  if (currentSpeed == 0) {
    wasMotorStopped = true;
    kickActive = false;
    setMotorHwFreq(currentFreqHz);
    setBuzzerHwFreq(currentFreqHz);
    ledcWrite(CH_MOTOR, 0);
    ledcWrite(CH_LED, 0);
    ledcWrite(CH_BUZZER_AUX, 0);
    return;
  }

  // Se o motor estava parado (0%) e acabou de partir (>0%), dispara pulso Kickstart de 45 ms
  if (wasMotorStopped) {
    wasMotorStopped = false;
    if (kickstartEnabled) {
      kickActive = true;
      kickEndMs = millis() + KICKSTART_MS;
      uint32_t kickDuty = (static_cast<uint32_t>(maxDutyPercent) * 255) / 100;
      setMotorHwFreq(200); // 200 Hz = alto torque de arranque
      ledcWrite(CH_MOTOR, kickDuty);
    }
  }

  if (!kickActive) {
    setMotorHwFreq(currentFreqHz);
    ledcWrite(CH_MOTOR, targetDutyValue);
  }

  ledcWrite(CH_LED, targetDutyValue);
  setBuzzerHwFreq(currentFreqHz);
  ledcWrite(CH_BUZZER_AUX, 128);
}

void updateKickstart() {
  if (kickActive && static_cast<int32_t>(millis() - kickEndMs) >= 0) {
    kickActive = false;
    setMotorHwFreq(currentFreqHz);
    ledcWrite(CH_MOTOR, targetDutyValue);
    ledcWrite(CH_LED, targetDutyValue);
  }
}

// ================= ROTAS WEB / API =================
void sendStateJson() {
  char json[220];
  snprintf(json, sizeof(json),
           "{\"speed\":%u,\"effDuty\":%u,\"freq\":%lu,\"minDuty\":%u,\"maxDuty\":%u,"
           "\"autoMode\":%s,\"vvvf\":%s,\"kick\":%s}",
           currentSpeed,
           effectivePercent,
           static_cast<unsigned long>(currentFreqHz),
           minDutyPercent,
           maxDutyPercent,
           autoTrainMode ? "true" : "false",
           vvvfSoundMode ? "true" : "false",
           kickstartEnabled ? "true" : "false");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleCtrl() {
  if (server.hasArg("stop")) {
    autoTrainMode = false;
    applyPwm(0, vvvfSoundMode ? 220 : currentFreqHz);
    sendStateJson();
    return;
  }

  if (server.hasArg("k")) {
    kickstartEnabled = (server.arg("k").toInt() == 1);
  }

  if (server.hasArg("min")) {
    minDutyPercent = static_cast<uint8_t>(constrain(server.arg("min").toInt(), 0, 65));
    applyPwm(currentSpeed, currentFreqHz);
  }

  if (server.hasArg("m")) {
    maxDutyPercent = static_cast<uint8_t>(constrain(server.arg("m").toInt(), 20, 98));
    applyPwm(currentSpeed, currentFreqHz);
  }

  if (server.hasArg("a")) {
    autoTrainMode = (server.arg("a").toInt() == 1);
    if (autoTrainMode) {
      autoNeedsInit = true;
    } else {
      applyPwm(currentSpeed, currentFreqHz);
    }
  }

  if (server.hasArg("v")) {
    vvvfSoundMode = (server.arg("v").toInt() == 1);
    if (vvvfSoundMode && !autoTrainMode) {
      applyPwm(currentSpeed, calcVvvfFreq(currentSpeed));
    }
  }

  if (server.hasArg("f")) {
    uint32_t f = constrain(server.arg("f").toInt(), 150, 8000);
    if (!autoTrainMode) {
      applyPwm(currentSpeed, f);
    }
  }

  if (server.hasArg("s")) {
    autoTrainMode = false;
    uint8_t s = static_cast<uint8_t>(constrain(server.arg("s").toInt(), 0, 100));
    uint32_t f = vvvfSoundMode ? calcVvvfFreq(s) : currentFreqHz;
    applyPwm(s, f);
  }

  sendStateJson();
}

void handleCaptiveRedirect() {
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/plain", "");
}

// ================= PILOTO AUTOMATICO (TREM) =================
void runAutoTrainStep() {
  static uint8_t phase = 0;
  static int16_t speed = 0;
  static uint32_t lastStepMs = 0;

  if (autoNeedsInit) {
    phase = 1;
    speed = (currentSpeed == 0) ? 1 : currentSpeed;
    lastStepMs = millis();
    autoNeedsInit = false;
    applyPwm(static_cast<uint8_t>(speed), calcVvvfFreq(static_cast<uint8_t>(speed)));
  }

  uint32_t now = millis();
  switch (phase) {
    case 0: // Parado 2s na estacao
      applyPwm(0, 220);
      if (now - lastStepMs >= 2000) {
        lastStepMs = now;
        speed = 1;
        phase = 1;
        applyPwm(1, calcVvvfFreq(1)); // Dispara Kickstart logo na saida!
      }
      break;

    case 1: // Acelerando 1% -> 100%
      if (now - lastStepMs >= 65) {
        lastStepMs = now;
        speed += 2;
        if (speed >= 100) {
          speed = 100;
          phase = 2;
        }
        applyPwm(static_cast<uint8_t>(speed), calcVvvfFreq(static_cast<uint8_t>(speed)));
      }
      break;

    case 2: // Cruzeiro 3s
      if (now - lastStepMs >= 3000) {
        lastStepMs = now;
        phase = 3;
      }
      break;

    case 3: // Freando 100% -> 0%
      if (now - lastStepMs >= 65) {
        lastStepMs = now;
        speed -= 2;
        if (speed <= 0) {
          speed = 0;
          applyPwm(0, 220);
          phase = 0;
        } else {
          applyPwm(static_cast<uint8_t>(speed), calcVvvfFreq(static_cast<uint8_t>(speed)));
        }
      }
      break;
  }
}

// ================= MONITOR SERIAL =================
void printInfo() {
  Serial.println("\n=== Controle Trem ESP32 (Kickstart + Zona Morta + Wi-Fi) ===");
  Serial.printf("1) Conecte o celular no Wi-Fi: %s\n", AP_SSID);
  Serial.printf("2) Abra no navegador: http://%s  (ou http://trem.local)\n",
                WiFi.softAPIP().toString().c_str());
  Serial.println("Comandos Serial: 0..100 (vel) | z32 (zona morta %) | m78/m95 (teto) | k (kick) | f500 | a");
}

void handleSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.isEmpty()) return;

  char c = tolower(cmd[0]);
  if (c == 'a') {
    autoTrainMode = !autoTrainMode;
    if (autoTrainMode) autoNeedsInit = true;
    Serial.printf(">> Piloto Automatico: %s\n", autoTrainMode ? "LIGADO" : "DESLIGADO");
  } else if (c == 'k') {
    kickstartEnabled = !kickstartEnabled;
    Serial.printf(">> Kickstart 45ms: %s\n", kickstartEnabled ? "LIGADO" : "DESLIGADO");
  } else if (c == 'z') {
    minDutyPercent = static_cast<uint8_t>(constrain(cmd.substring(1).toInt(), 0, 65));
    applyPwm(currentSpeed, currentFreqHz);
    Serial.printf(">> PWM Minimo (Zona Morta): %u%%\n", minDutyPercent);
  } else if (c == 'f') {
    uint32_t f = constrain(cmd.substring(1).toInt(), 150, 8000);
    vvvfSoundMode = false;
    applyPwm(currentSpeed, f);
    Serial.printf(">> Freq PWM: %lu Hz\n", static_cast<unsigned long>(currentFreqHz));
  } else if (c == 'm') {
    maxDutyPercent = static_cast<uint8_t>(constrain(cmd.substring(1).toInt(), 20, 98));
    applyPwm(currentSpeed, currentFreqHz);
    Serial.printf(">> Teto PWM: %u%%\n", maxDutyPercent);
  } else if (isDigit(c)) {
    autoTrainMode = false;
    uint8_t s = static_cast<uint8_t>(constrain(cmd.toInt(), 0, 100));
    applyPwm(s, vvvfSoundMode ? calcVvvfFreq(s) : currentFreqHz);
    Serial.printf(">> Velocidade: %u%% (PWM Real: %u%% | %lu Hz)\n",
                  currentSpeed, effectivePercent,
                  static_cast<unsigned long>(currentFreqHz));
  } else {
    printInfo();
  }
}

void setup() {
  Serial.begin(115200);

  ledcSetup(CH_MOTOR, currentFreqHz, PWM_RES_BITS);
  ledcAttachPin(MOTOR_PWM_PIN, CH_MOTOR);

  ledcSetup(CH_LED, currentFreqHz, PWM_RES_BITS);
  ledcAttachPin(LED_PIN, CH_LED);

  ledcSetup(CH_BUZZER_AUX, currentFreqHz, PWM_RES_BITS);
  ledcAttachPin(BUZZER_AUX_PIN, CH_BUZZER_AUX);

  applyPwm(0, 220);

  WiFi.mode(WIFI_AP);
  if (strlen(AP_PASS) >= 8) {
    WiFi.softAP(AP_SSID, AP_PASS);
  } else {
    WiFi.softAP(AP_SSID);
  }
  WiFi.setTxPower(WIFI_POWER_11dBm);
  delay(100);

  dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
  dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());
  MDNS.begin("trem");

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/state", HTTP_GET, sendStateJson);
  server.on("/api/ctrl", HTTP_GET, handleCtrl);
  server.on("/generate_204", HTTP_GET, handleCaptiveRedirect);
  server.on("/gen_204", HTTP_GET, handleCaptiveRedirect);
  server.on("/hotspot-detect.html", HTTP_GET, handleCaptiveRedirect);
  server.on("/ncsi.txt", HTTP_GET, handleCaptiveRedirect);
  server.on("/connecttest.txt", HTTP_GET, handleCaptiveRedirect);
  server.onNotFound(handleRoot);
  server.begin();

  for (int i = 0; i < 3; i++) {
    ledcWrite(CH_LED, 200);
    delay(120);
    ledcWrite(CH_LED, 0);
    delay(120);
  }

  printInfo();
}

void loop() {
  updateKickstart();
  dnsServer.processNextRequest();
  server.handleClient();
  handleSerial();

  if (autoTrainMode) {
    runAutoTrainStep();
  }
}
