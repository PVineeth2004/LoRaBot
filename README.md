# LoRaBot 🤖

Dual-mode ESP32 robot controlled over LoRa (433MHz).  
Switch between **Manual** (joystick) and **Autonomous** (line following + obstacle avoidance) with a single button press.

---

## Features

- 📡 **LoRa SX1278** — long range wireless (200–500m open field)
- 🎮 **Manual mode** — real-time joystick differential drive
- 🤖 **Autonomous mode** — IR line following + servo-scan obstacle avoidance
- 🔄 **Mode switching** — press joystick button to toggle
- 🛑 **Safety watchdog** — motors stop if LoRa signal lost >2 seconds
- ⚡ **Strict line following** — robot won't move unless black tape detected

---

## Hardware

### Transmitter
| Component | Details |
|---|---|
| MCU | ESP32 Dev Module |
| LoRa | SX1278 433MHz + antenna |
| Joystick | Dual axis + push button |
| Power | USB or 3.7V LiPo |

### Receiver (Robot)
| Component | Details |
|---|---|
| MCU | ESP32 Dev Module |
| LoRa | SX1278 433MHz + antenna |
| Motor Driver | L298N |
| Motors | 2x DC gear motors |
| IR Array | 5-channel (S3, S4, S5 used) |
| Ultrasonic | HC-SR04 (mounted on servo) |
| Servo | SG90 |
| Power | 7.4V 2S LiPo (motors) + 5V ESP32 |

---

## Libraries

Install via Arduino IDE → Tools → Manage Libraries:

| Library | Author |
|---|---|
| LoRa | Sandeep Mistry |
| ESP32Servo | Kevin Harrington |

---

## LoRa Configuration

Both TX and RX must match:

| Parameter | Value |
|---|---|
| Frequency | 433 MHz |
| Spreading Factor | 10 |
| Bandwidth | 125 kHz |
| Coding Rate | 4/5 |
| Sync Word | 0xF3 |
| TX Power | 20 dBm |
| CRC | Enabled |

---

## How to Use

1. Upload `transmitter/transmitter.ino` → Transmitter ESP32
2. Upload `receiver/receiver.ino` → Receiver ESP32
3. Power both boards
4. Place robot on black tape track
5. Press joystick button → toggle MANUAL / AUTONOMOUS

### Mode Behaviour
| Mode | Behaviour |
|---|---|
| MANUAL | Joystick controls robot via LoRa |
| AUTO | Follows black tape, avoids obstacles with servo scan |

---

## Packet Format

Transmitter sends CSV every 80ms:
```
"X,Y,MODE"
X    = -1000 to +1000  (joystick left/right)
Y    = -1000 to +1000  (joystick forward/back)
MODE = 1 (AUTO) or 0 (MANUAL)
```

---

## Tuning

Edit in `receiver/receiver.ino`:

```cpp
#define LEFT_BIAS     15   // increase if left motor faster
#define RIGHT_BOOST   40   // increase if right motor weaker
#define BASE_SPEED    85   // straight line speed
#define SOFT_OUTER   105   // fast wheel on gentle curve
#define SOFT_INNER    45   // slow wheel on gentle curve
#define OBSTACLE_DIST 20   // cm to trigger avoidance
#define CLEAR_DIST    28   // cm to consider side clear
```

---

## Project Structure

```
LoRaBot/
├── README.md
├── LICENSE
├── .gitignore
├── transmitter/
│   └── transmitter.ino
├── receiver/
│   └── receiver.ino
└── docs/
    ├── connections.md
    └── pin_mapping.md
```

---

## Push to GitHub

```bash
git init
git add .
git commit -m "LoRaBot — manual + autonomous mode with LoRa, IR, ultrasonic"
git remote add origin https://github.com/YOURUSERNAME/LoRaBot.git
git branch -M main
git push -u origin main
```

---

## Team

Built as part of ECE group project — Amrita University.
