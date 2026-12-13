# 🚆 Driver Motor Trem ESP32 (PWM + Áudio VVVF + Painel Celular Wi-Fi)

Controlador PWM embarcado em **ESP32 DevKit V1** para acionamento de motor DC de **3 V** (ferromodelismo / trem de brinquedo) utilizando transistor **2N2222**, com simulação sonora de inversor de tração (**VVVF**) em buzzer passivo, **pulso de partida (*Kickstart*)**, **compensação de zona morta** e **interface web responsiva para celular** (100% offline via Wi-Fi Access Point próprio).

---

## ✨ Principais Recursos

- **📱 Controle pelo Celular (Sem App / 100% Offline):** cria a rede Wi-Fi `Trem_ESP32` com Portal Cativo em `http://192.168.4.1` (`http://trem.local`).
- **⚡ Impulso de Partida (*Kickstart* `45 ms` em `200 Hz`):** vence o atrito estático inicial das escovas ao sair do `0%`, permitindo rodar em marcha lenta suave sem travar.
- **🎯 Compensação de Zona Morta Ajustável:** mapeia `1%` a `100%` da alavanca diretamente na faixa útil do motor (ex.: `32%` a `78%` de PWM real), eliminando faixa morta no controle.
- **🎵 Frequência Sonora PWM (Inversor VVVF):** varia automaticamente de `220 Hz` a `1050 Hz` conforme a velocidade (ou permite ajuste manual livre de `150 Hz` a `4000 Hz`).
- **🔄 Piloto Automático:** ciclo automático de partida na estação, aceleração gradual, velocidade de cruzeiro e frenagem suave.
- **🛡️ Proteção de Alimentação:** perfis rápidos para **USB / Powerbank via `VIN` (Teto 78%)** ou **Bateria 3 V dedicada (Teto 95%)**, além de potência de rádio Wi-Fi otimizada (`11 dBm`) para economizar corrente da porta USB.

---

## 🧰 Lista de Componentes

| Componente | Especificação / Função |
| :--- | :--- |
| **Microcontrolador** | ESP32 DOIT DevKit V1 (30 ou 38 pinos) |
| **Transistor NPN** | `2N2222` / `2N2222A` / `PN2222A` (chaveamento *low-side* do motor) |
| **Resistor de Base** | `1x 1 kΩ` (ou `2x 1 kΩ` em paralelo = `500 Ω` para maior torque de partida) |
| **Diodo Flyback** | `1N4007` (proteção contra picos de tensão reversa da bobina do motor) |
| **Capacitor** | Cerâmico `104` (`100 nF` / `0,1 µF`) em paralelo com o motor (filtro de ruído das escovas) |
| **Motor** | Motor DC `3 V` |
| **Buzzer (Opcional)** | Buzzer **passivo** (em paralelo com o motor no coletor do `2N2222`, ou piezo `< 5 mA` no `GPIO 26`) |

---

## 🔌 Esquemas de Ligação

### Opção A — Chicote único de 3 fios (`VIN` • `GND` • `D13`) via Cabo USB ou Powerbank
> **Importante:** nesta montagem alimentada pelo pino `VIN`, **não** conecte a bateria de `3 V` junto ao circuito e mantenha selecionado no celular **`USB VIN 5V (Teto 78%)`**.

```text
  Canto do ESP32 DevKit V1 (ao lado da USB)
 ┌─────────┐
 │     VIN ┼──────┬──────────────┬───────────────┬──────────────┐
 │         │      │ (+)          │ Faixa cinza   │              │ (+)
 │         │   ┌──┴──┐        ───┴───         ───┴───        ┌──┴───┐
 │         │   │MOTOR│         ▲ 1N4007       ───┬─── 104    │BUZZER│
 │         │   │ 3V  │        ───┬───         (100nF)        │PASS. │
 │         │   └──┬──┘           │               │           └──┬───┘
 │         │      │ (-)          │ Sem faixa     │              │ (-)
 │         │      └──────────────┴───────┬───────┴──────────────┘
 │         │                             │
 │         │                           │ /  Coletor (C)
 │     D13 ┼───[ 2x 1kΩ paralelo ]─────┤    2N2222 (Base B)
 │         │        (500 Ω)            │ \  Emissor (E)
 │         │                             │
 │     GND ┼─────────────────────────────┘
 └─────────┘
```

### Opção B — Bateria `3 V` Original do Trem + ESP32 na USB/Powerbank
1. **Deixe o pino `VIN` (e `3V3`) do ESP32 totalmente desconectado.**
2. Ligue o **`+3V` da bateria** somente no `+` do motor (junto com a faixa cinza do `1N4007`, capacitor `104` e `+` do buzzer).
3. Una o **`-` da bateria** ao **`GND` do ESP32** e ao **Emissor (`E`)** do `2N2222`.
4. No painel do celular, selecione **`Fonte 3V (Teto 95%)`**.

> ⚠️ **Atenção à pinagem do transistor `2N2222`** (olhando a face chata de frente, terminais para baixo):
> - `2N2222A` / `PN2222A`: **`E - B - C`** (da esquerda para a direita).
> - `P2N2222A` (começando com a letra **P**): invertido (**`C - B - E`**).

---

## 📱 Como Controlar pelo Celular

1. Alimente o ESP32 pela USB ou *Powerbank* (o LED azul no `GPIO 2` pisca **3 vezes** indicando que o Wi-Fi iniciou; o motor parte em `0%` por segurança).
2. Conecte o Wi-Fi do celular na rede **`Trem_ESP32`** (rede aberta).
3. Caso o painel não abra sozinho pelo Portal Cativo, acesse no navegador:
   ```text
   http://192.168.4.1
   ```
4. Utilize a alavanca de potência, o botão **`PARADA IMEDIATA (0%)`**, o ajuste fino de **`PWM Mínimo (Tira Zona Morta)`** e os modos de som e piloto automático.

---

## 💻 Comandos via Monitor Serial (`115200` baud)

Também é possível operar e monitorar via porta serial USB:
- `0` a `100` — define a velocidade manual em `%`
- `z<0..65>` — ajusta o PWM mínimo da zona morta (ex.: `z32`)
- `m<20..98>` — ajusta o teto máximo de PWM (ex.: `m78` para `VIN`, `m95` para bateria `3 V`)
- `f<150..8000>` — fixa a frequência sonora do PWM em `Hz` (ex.: `f600`)
- `k` — ativa/desativa o pulso de *Kickstart* (`45 ms`)
- `a` — ativa/desativa o modo **Piloto Automático**

---

## 🛠️ Compilação e Gravação (PlatformIO)

Estrutura do projeto:
```text
├── platformio.ini   # Configuração da placa esp32doit-devkit-v1
├── src/
│   ├── main.cpp     # Controle PWM LEDC, Kickstart, Wi-Fi SoftAP, DNS e API HTTP
│   └── web_ui.h     # Interface mobile HTML/CSS/JS embarcada em PROGMEM
└── README.md
```

Comandos principais:
```powershell
# Compilar
pio run

# Compilar e gravar no ESP32
pio run --target upload

# Abrir Monitor Serial (115200 baud)
pio device monitor
```
