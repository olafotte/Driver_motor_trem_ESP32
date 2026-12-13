#pragma once
#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<title>Controle Trem ESP32</title>
<style>
  :root {
    --bg: #0f172a;
    --card: #1e293b;
    --card-border: #334155;
    --text: #f8fafc;
    --muted: #94a3b8;
    --accent: #38bdf8;
    --accent-glow: rgba(56, 189, 248, 0.25);
    --green: #22c55e;
    --amber: #f59e0b;
    --red: #ef4444;
  }
  * {
    box-sizing: border-box;
    -webkit-tap-highlight-color: transparent;
    user-select: none;
  }
  body {
    margin: 0;
    padding: 14px;
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
    background: radial-gradient(circle at top, #1e293b 0%, #0f172a 70%);
    color: var(--text);
    min-height: 100vh;
    touch-action: manipulation;
  }
  .wrap {
    max-width: 440px;
    margin: 0 auto;
    display: flex;
    flex-direction: column;
    gap: 12px;
  }
  .header {
    display: flex;
    align-items: center;
    justify-content: space-between;
    padding: 4px 2px;
  }
  .title {
    font-size: 1.15rem;
    font-weight: 700;
    letter-spacing: -0.02em;
    display: flex;
    align-items: center;
    gap: 8px;
  }
  .badge {
    font-size: 0.75rem;
    font-weight: 600;
    padding: 4px 10px;
    border-radius: 999px;
    background: rgba(34, 197, 94, 0.15);
    color: var(--green);
    border: 1px solid rgba(34, 197, 94, 0.35);
    display: flex;
    align-items: center;
    gap: 6px;
  }
  .badge.offline {
    background: rgba(239, 68, 68, 0.15);
    color: var(--red);
    border-color: rgba(239, 68, 68, 0.35);
  }
  .dot {
    width: 7px;
    height: 7px;
    border-radius: 50%;
    background: currentColor;
  }
  .card {
    background: var(--card);
    border: 1px solid var(--card-border);
    border-radius: 16px;
    padding: 15px;
    box-shadow: 0 8px 20px rgba(0, 0, 0, 0.28);
  }
  .telemetry {
    display: grid;
    grid-template-columns: repeat(3, 1fr);
    gap: 8px;
    text-align: center;
  }
  .stat {
    background: rgba(15, 23, 42, 0.65);
    border: 1px solid rgba(51, 65, 85, 0.7);
    border-radius: 12px;
    padding: 10px 6px;
  }
  .stat-label {
    font-size: 0.7rem;
    color: var(--muted);
    text-transform: uppercase;
    letter-spacing: 0.04em;
  }
  .stat-val {
    font-size: 1.35rem;
    font-weight: 800;
    margin-top: 3px;
    font-variant-numeric: tabular-nums;
  }
  .stat-sub {
    font-size: 0.68rem;
    color: var(--muted);
    margin-top: 2px;
  }
  .bar-bg {
    width: 100%;
    height: 10px;
    background: #0f172a;
    border-radius: 999px;
    overflow: hidden;
    margin-top: 12px;
    border: 1px solid #334155;
  }
  .bar-fill {
    height: 100%;
    width: 0%;
    background: linear-gradient(90deg, #38bdf8, #22c55e, #f59e0b);
    transition: width 0.12s ease-out;
  }
  .section-head {
    display: flex;
    justify-content: space-between;
    align-items: baseline;
    margin-bottom: 8px;
  }
  .section-title {
    font-size: 0.9rem;
    font-weight: 700;
    color: #e2e8f0;
  }
  .section-val {
    font-size: 0.98rem;
    font-weight: 700;
    color: var(--accent);
    font-variant-numeric: tabular-nums;
  }
  input[type=range] {
    -webkit-appearance: none;
    appearance: none;
    width: 100%;
    height: 36px;
    background: transparent;
    margin: 2px 0 8px;
  }
  input[type=range]::-webkit-slider-runnable-track {
    height: 12px;
    border-radius: 999px;
    background: #0f172a;
    border: 1px solid #475569;
  }
  input[type=range]::-webkit-slider-thumb {
    -webkit-appearance: none;
    appearance: none;
    width: 30px;
    height: 30px;
    border-radius: 50%;
    background: var(--accent);
    border: 3px solid #fff;
    margin-top: -10px;
    box-shadow: 0 0 14px var(--accent-glow);
  }
  .btn-row {
    display: grid;
    grid-template-columns: repeat(5, 1fr);
    gap: 6px;
  }
  .btn-row-4 {
    display: grid;
    grid-template-columns: repeat(4, 1fr);
    gap: 6px;
  }
  .btn-row-2 {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 8px;
  }
  button {
    font-family: inherit;
    font-size: 0.84rem;
    font-weight: 700;
    color: var(--text);
    background: #0f172a;
    border: 1px solid #475569;
    border-radius: 10px;
    padding: 10px 6px;
    cursor: pointer;
    transition: transform 0.06s, background 0.15s, border-color 0.15s;
  }
  button:active {
    transform: scale(0.96);
  }
  button.active {
    background: rgba(56, 189, 248, 0.2);
    border-color: var(--accent);
    color: var(--accent);
  }
  button.mode-amber.active {
    background: rgba(245, 158, 11, 0.2);
    border-color: var(--amber);
    color: var(--amber);
  }
  .btn-stop {
    width: 100%;
    padding: 16px;
    font-size: 1.05rem;
    font-weight: 800;
    letter-spacing: 0.03em;
    background: linear-gradient(180deg, #ef4444, #dc2626);
    border: 1px solid #f87171;
    border-radius: 14px;
    color: #fff;
    box-shadow: 0 6px 18px rgba(239, 68, 68, 0.35);
  }
  .toggle-row {
    display: flex;
    align-items: center;
    justify-content: space-between;
    padding-top: 10px;
    margin-top: 10px;
    border-top: 1px solid rgba(51, 65, 85, 0.7);
    font-size: 0.84rem;
    color: #cbd5e1;
    gap: 8px;
  }
  .sub-note {
    font-size: 0.72rem;
    color: var(--muted);
    margin-top: -2px;
    margin-bottom: 6px;
  }
  .hint {
    font-size: 0.72rem;
    color: var(--muted);
    text-align: center;
    padding: 2px 6px 8px;
    line-height: 1.35;
  }
  .disabled-area {
    opacity: 0.45;
    pointer-events: none;
  }
</style>
</head>
<body>
<div class="wrap">
  <div class="header">
    <div class="title">🚆 Trem ESP32 PWM</div>
    <div id="connBadge" class="badge"><span class="dot"></span><span id="connText">Conectado</span></div>
  </div>

  <!-- Telemetria -->
  <div class="card">
    <div class="telemetry">
      <div class="stat">
        <div class="stat-label">Velocidade</div>
        <div class="stat-val" id="valSpeed">0%</div>
        <div class="stat-sub" id="valMode">Manual</div>
      </div>
      <div class="stat">
        <div class="stat-label">PWM Real</div>
        <div class="stat-val" id="valDuty">0%</div>
        <div class="stat-sub" id="valVolt">~0.0 V</div>
      </div>
      <div class="stat">
        <div class="stat-label">Som PWM</div>
        <div class="stat-val" id="valFreq">220</div>
        <div class="stat-sub">Hz (Buzzer)</div>
      </div>
    </div>
    <div class="bar-bg"><div id="powerBar" class="bar-fill"></div></div>
  </div>

  <!-- Alavanca de Velocidade -->
  <div class="card">
    <div class="section-head">
      <span class="section-title">Potência / Acelerador</span>
      <span class="section-val" id="lblSpeed">0%</span>
    </div>
    <input type="range" id="sliderSpeed" min="0" max="100" value="0">
    <div class="btn-row" style="margin-bottom:8px;">
      <button onclick="setSpeed(0)">0%</button>
      <button onclick="setSpeed(10)">10%</button>
      <button onclick="setSpeed(35)">35%</button>
      <button onclick="setSpeed(70)">70%</button>
      <button onclick="setSpeed(100)">100%</button>
    </div>
    <div class="btn-row-2">
      <button onclick="stepSpeed(-5)">− 5%</button>
      <button onclick="stepSpeed(5)">+ 5%</button>
    </div>
  </div>

  <!-- Parada de Emergencia -->
  <button class="btn-stop" onclick="emergencyStop()">⏹ PARADA IMEDIATA (0%)</button>

  <!-- Ajuste de Partida (Kickstart + Zona Morta) -->
  <div class="card">
    <div class="section-head">
      <span class="section-title">PWM Mínimo (Tira Zona Morta)</span>
      <span class="section-val" id="lblMin">32%</span>
    </div>
    <div class="sub-note">Faz o 1% da alavanca já começar no ponto em que o motor gira</div>
    <input type="range" id="sliderMin" min="0" max="55" step="1" value="32">
    <div class="toggle-row">
      <span>⚡ Impulso de Partida (Kickstart 45 ms)</span>
      <button id="btnKick" class="active" onclick="toggleKick()" style="padding:7px 12px;">Ligado</button>
    </div>
  </div>

  <!-- Frequencia Sonora PWM -->
  <div class="card">
    <div class="section-head">
      <span class="section-title">Frequência Sonora (PWM)</span>
      <span class="section-val" id="lblFreq">220 Hz</span>
    </div>
    <div id="freqControls">
      <input type="range" id="sliderFreq" min="150" max="4000" step="10" value="220">
      <div class="btn-row-4">
        <button onclick="setFreq(200)">200 Hz</button>
        <button onclick="setFreq(500)">500 Hz</button>
        <button onclick="setFreq(1000)">1.0 kHz</button>
        <button onclick="setFreq(2200)">2.2 kHz</button>
      </div>
    </div>
    <div class="toggle-row">
      <span>🎵 Som Inversor de Trem (220→1050 Hz)</span>
      <button id="btnVvvf" onclick="toggleVvvf()" style="padding:7px 12px;">Ligado</button>
    </div>
  </div>

  <!-- Modos & Protecao de Alimentacao -->
  <div class="card">
    <div class="section-head">
      <span class="section-title">Modo & Alimentação do Motor 3V</span>
    </div>
    <div class="btn-row-2" style="margin-bottom:10px;">
      <button id="btnManual" class="active" onclick="setAuto(0)">🖐 Manual</button>
      <button id="btnAuto" class="mode-amber" onclick="setAuto(1)">🔄 Piloto Auto</button>
    </div>
    <div class="btn-row-2">
      <button id="btnCap78" class="active" onclick="setCap(78)">USB VIN 5V (Teto 78%)</button>
      <button id="btnCap95" onclick="setCap(95)">Fonte 3V (Teto 95%)</button>
    </div>
  </div>

  <div class="hint">
    D13 (GPIO 13) → Resistor → Base 2N2222 • LED no GPIO 2 • Piezo Aux no GPIO 26
  </div>
</div>

<script>
  let state = {
    speed: 0,
    effDuty: 0,
    freq: 220,
    minDuty: 32,
    maxDuty: 78,
    autoMode: false,
    vvvf: true,
    kick: true
  };
  let sendTimer = null;
  let pendingParams = null;
  let isFetching = false;
  let lastTouchMs = 0;

  const elSpeed = document.getElementById('sliderSpeed');
  const elMin   = document.getElementById('sliderMin');
  const elFreq  = document.getElementById('sliderFreq');

  function calcEffDuty(spd, minD, maxD) {
    if (spd <= 0) return 0;
    const lo = Math.min(minD, maxD);
    return Math.round(lo + ((spd - 1) * (maxD - lo)) / 99);
  }

  function calcVvvf(spd) {
    return Math.round(220 + (spd * 830) / 100);
  }

  function updateUI(fromServer) {
    const effDuty = fromServer && (state.effDuty !== undefined)
      ? state.effDuty
      : calcEffDuty(state.speed, state.minDuty, state.maxDuty);
    const supplyV = (state.maxDuty <= 82) ? 3.8 : 3.0;
    const avgV = ((effDuty / 100) * supplyV).toFixed(1);

    document.getElementById('valSpeed').textContent = state.speed + '%';
    document.getElementById('lblSpeed').textContent = state.speed + '%';
    document.getElementById('valDuty').textContent  = effDuty + '%';
    document.getElementById('valVolt').textContent  = '~' + avgV + ' V';
    document.getElementById('valFreq').textContent  = state.freq;
    document.getElementById('lblFreq').textContent  = state.freq + ' Hz';
    document.getElementById('lblMin').textContent   = state.minDuty + '%';
    document.getElementById('valMode').textContent  = state.autoMode ? 'Piloto Auto' : 'Manual';
    document.getElementById('powerBar').style.width = state.speed + '%';

    if (!fromServer || (Date.now() - lastTouchMs > 600)) {
      elSpeed.value = state.speed;
      elMin.value   = state.minDuty;
      elFreq.value  = state.freq;
    }

    const kickBtn = document.getElementById('btnKick');
    kickBtn.textContent = state.kick ? 'Ligado' : 'Deslig.';
    kickBtn.classList.toggle('active', state.kick);

    const vvvfBtn = document.getElementById('btnVvvf');
    vvvfBtn.textContent = state.vvvf ? 'Ligado' : 'Livre';
    vvvfBtn.classList.toggle('active', state.vvvf);
    document.getElementById('freqControls').classList.toggle('disabled-area', state.vvvf || state.autoMode);

    document.getElementById('btnManual').classList.toggle('active', !state.autoMode);
    document.getElementById('btnAuto').classList.toggle('active', state.autoMode);

    document.getElementById('btnCap78').classList.toggle('active', state.maxDuty <= 82);
    document.getElementById('btnCap95').classList.toggle('active', state.maxDuty > 82);
  }

  function setOnline(ok) {
    const b = document.getElementById('connBadge');
    b.classList.toggle('offline', !ok);
    document.getElementById('connText').textContent = ok ? 'Conectado' : 'Sem sinal';
  }

  async function flushSend() {
    if (!pendingParams || isFetching) return;
    const qs = pendingParams;
    pendingParams = null;
    isFetching = true;
    try {
      const r = await fetch('/api/ctrl?' + qs, { cache: 'no-store' });
      if (r.ok) {
        const d = await r.json();
        Object.assign(state, d);
        setOnline(true);
        updateUI(true);
      }
    } catch (e) {
      setOnline(false);
    } finally {
      isFetching = false;
      if (pendingParams) flushSend();
    }
  }

  function queueCtrl(params) {
    lastTouchMs = Date.now();
    pendingParams = new URLSearchParams(params).toString();
    if (!sendTimer) {
      sendTimer = setTimeout(() => {
        sendTimer = null;
        flushSend();
      }, 40);
    }
  }

  elSpeed.addEventListener('input', () => {
    state.autoMode = false;
    state.speed = parseInt(elSpeed.value, 10);
    if (state.vvvf) state.freq = calcVvvf(state.speed);
    updateUI(false);
    queueCtrl({ s: state.speed });
  });

  elMin.addEventListener('input', () => {
    state.minDuty = parseInt(elMin.value, 10);
    updateUI(false);
    queueCtrl({ min: state.minDuty });
  });

  elFreq.addEventListener('input', () => {
    state.vvvf = false;
    state.freq = parseInt(elFreq.value, 10);
    updateUI(false);
    queueCtrl({ f: state.freq, v: 0 });
  });

  function setSpeed(s) {
    state.autoMode = false;
    state.speed = Math.max(0, Math.min(100, s));
    if (state.vvvf) state.freq = calcVvvf(state.speed);
    updateUI(false);
    queueCtrl({ s: state.speed });
  }

  function stepSpeed(delta) {
    setSpeed(state.speed + delta);
  }

  function emergencyStop() {
    state.autoMode = false;
    state.speed = 0;
    updateUI(false);
    pendingParams = 'stop=1';
    flushSend();
  }

  function toggleKick() {
    state.kick = !state.kick;
    updateUI(false);
    queueCtrl({ k: state.kick ? 1 : 0 });
  }

  function setFreq(f) {
    state.vvvf = false;
    state.freq = f;
    updateUI(false);
    queueCtrl({ f: f, v: 0 });
  }

  function toggleVvvf() {
    state.vvvf = !state.vvvf;
    updateUI(false);
    queueCtrl({ v: state.vvvf ? 1 : 0 });
  }

  function setAuto(a) {
    state.autoMode = (a === 1);
    updateUI(false);
    queueCtrl({ a: a });
  }

  function setCap(m) {
    state.maxDuty = m;
    updateUI(false);
    queueCtrl({ m: m });
  }

  async function pollState() {
    if (!isFetching && (Date.now() - lastTouchMs > 500)) {
      try {
        const r = await fetch('/api/state', { cache: 'no-store' });
        if (r.ok) {
          const d = await r.json();
          Object.assign(state, d);
          setOnline(true);
          updateUI(true);
        }
      } catch (e) {
        setOnline(false);
      }
    }
  }

  setInterval(pollState, 450);
  pollState();
</script>
</body>
</html>
)rawliteral";
