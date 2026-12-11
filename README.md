# LoRaBot

A dual-mode ESP32 robot controlled over LoRa (433MHz). Supports manual joystick control and autonomous line following with obstacle avoidance. Mode is toggled by pressing the joystick button on the transmitter.

---

## Features

- Long range wireless control via LoRa SX1278 at 433MHz
- Manual mode — real-time joystick differential drive over LoRa
- Autonomous mode — IR line following with servo-scan obstacle avoidance
- Mode switching — press joystick button to toggle between modes
- Safety watchdog — motors stop automatically if LoRa signal is lost for more than 2 seconds
- Strict line following — robot does not move unless black tape is detected under sensors

---

## Hardware

### Transmitter
| Component | Details |
|---|---|
| MCU | ESP32 Dev Module |
| LoRa | SX1278 433MHz with antenna |
| Joystick | Dual axis with push button |
| Power | USB or 3.7V LiPo via VIN |

### Receiver
| Component | Details |
|---|---|
| MCU | ESP32 Dev Module |
| LoRa | SX1278 433MHz with antenna |
| Motor Driver | L298N |
| Motors | 2x DC gear motors |
| IR Array | 5-channel digital (S3, S4, S5 used) |
| Ultrasonic | HC-SR04 mounted on servo |
| Servo | SG90 |
| Chassis | 4WD car chassis |
| Power | 7.4V 2S LiPo for motors, 5V for ESP32 |

---

## Libraries Required

Install via Arduino IDE — Tools — Manage Libraries:

| Library | Author |
|---|---|
| LoRa | Sandeep Mistry |
| ESP32Servo | Kevin Harrington |

---

## LoRa Configuration

Both transmitter and receiver must use identical settings:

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

## Upload Instructions

1. Install ESP32 board support in Arduino IDE
2. Install required libraries listed above
3. Upload transmitter/transmitter.ino to the transmitter ESP32
4. Upload receiver/receiver.ino to the receiver ESP32
5. Power both boards
6. Place robot on black tape track
7. Press joystick button to switch between MANUAL and AUTONOMOUS

---

## Packet Format

Transmitter sends a CSV string every 80ms:

```
X,Y,MODE
```

- X = joystick left/right, range -1000 to +1000
- Y = joystick forward/back, range -1000 to +1000
- MODE = 1 for autonomous, 0 for manual

---

## Tuning

These values in receiver.ino can be adjusted for your hardware:

```cpp
#define LEFT_BIAS     15   // increase if left motor runs faster than right
#define RIGHT_BOOST   40   // increase if right motor is weaker
#define BASE_SPEED    85   // straight line speed in autonomous mode
#define SOFT_OUTER   105   // faster wheel speed on gentle curves
#define SOFT_INNER    45   // slower wheel speed on gentle curves
#define OBSTACLE_DIST 20   // distance in cm to trigger obstacle avoidance
#define CLEAR_DIST    28   // distance in cm to consider a side clear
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

## Team

Built as part of ECE group project at Amrita University.
Supervised by Dr. Vishnu.
