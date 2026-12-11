# LoRaBot — LoRa Controlled Robot with Autonomous Line Following

A dual-mode ESP32 robot controlled over long-range LoRa (433 MHz).
The robot boots in AUTONOMOUS mode and the operator claims MANUAL
control with the joystick button.

---

## Features

- **Long range control** — LoRa SX1278 at SF10, 20 dBm (range not yet measured)
- **Manual mode** — joystick differential drive over LoRa
- **Autonomous mode** — follows black tape using three IR channels
- **Obstacle avoidance** — servo-mounted ultrasonic scans left and right, picks the clearer side
- **Selectable failsafe** — on link loss, either continue autonomously or stop (compile-time choice)
- **Strict autonomous** — in AUTO the robot does not move unless tape is detected
- **Instrumented** — serial logs carry RSSI, SNR, transmit air-time, link-loss timing and line-reacquisition time

---

## Build Configuration

Three defines at the top of `receiver/receiver.ino` select the build.
The active values are printed on the serial port at boot, so every log
identifies the build that produced it.

| Define | Values | Meaning |
|---|---|---|
| `FAILSAFE_AUTO` | 1 | on link loss, hand over to autonomous patrol (fail-operational) |
| | 0 | on link loss, stop the motors (fail-stop) |
| `MANUAL_MODE_VALUE` | 1 | mode field value meaning MANUAL; robot boots AUTONOMOUS |
| | 0 | robot boots MANUAL |
| `REQUIRE_FIRST_PKT` | 1 | stay stopped until the first valid frame ever arrives |
| | 0 | run autonomously from power-on with no transmitter present |

`MODE_MANUAL` in `transmitter/transmitter.ino` must match
`MANUAL_MODE_VALUE` in the receiver, or the two modes invert.

---

## Hardware

### Transmitter
- ESP32
- LoRa SX1278 module (433 MHz) with antenna
- Joystick module (VRX, VRY, SW)

### Receiver (robot)
- ESP32
- LoRa SX1278 module (433 MHz) with antenna
- L298N motor driver
- 2x BO geared DC motors
- 5-channel IR array, three working channels used as left / centre / right
- HC-SR04 ultrasonic sensor
- SG90 servo (ultrasonic mounted on it)
- 2x 18650 cells in series, 7.4 V, for the motors; ESP32 runs from the L298N 5 V regulator

---

## Libraries Required

Arduino IDE, Tools, Manage Libraries:

| Library | Install name |
|---|---|
| LoRa | `LoRa` by Sandeep Mistry |
| ESP32Servo | `ESP32Servo` |

Requires ESP32 Arduino core 3.x — `ledcAttach()` is not present in core 2.x.

---

## LoRa Configuration

Both nodes must match.

| Parameter | Value |
|---|---|
| Frequency | 433 MHz |
| Spreading factor | 10 |
| Bandwidth | 125 kHz |
| Coding rate | 4/5 |
| Sync word | 0xF3 |
| TX power | 20 dBm |
| CRC | enabled |

At SF10 a 5 to 13 byte frame occupies roughly 248 to 289 ms of air
time. `LoRa.endPacket()` blocks for that duration, so the nominal
80 ms transmit interval is not achieved and the real command rate is
about 3.5 to 4 frames per second. The transmitter prints the measured
`airtime_ms` on every frame.

---

## Packet Format

Sent by the transmitter as plain ASCII:

    "X,Y,MODE"

    X    = -1000 to +1000   joystick left/right
    Y    = -1000 to +1000   joystick forward/back
    MODE = 1 (MANUAL) or 0 (AUTONOMOUS), per MODE_MANUAL

---

## How to Use

1. Upload `transmitter/transmitter.ino` to the transmitter ESP32
2. Upload `receiver/receiver.ino` to the receiver ESP32
3. Power both boards
4. Place the robot on the black tape track
5. The robot starts in AUTONOMOUS; press the joystick button to take MANUAL control, press again to return

### Modes
| Mode | Behaviour |
|---|---|
| AUTONOMOUS | follows black tape, scans and bypasses obstacles |
| MANUAL | joystick differential drive over LoRa |
| Link lost | per `FAILSAFE_AUTO`: continue autonomously, or stop |

---

## Serial Log Fields

| Tag | Carries |
|---|---|
| `[CFG]` | the build's configuration, printed once at boot |
| `[TX]` | frame number, axes, mode, payload length, measured air-time |
| `[RX]` | axes, mode, RSSI, SNR, payload length |
| `[LINKLOST]` | time since the last frame when loss was detected, and the active policy |
| `[LINKOK]` | total outage duration on recovery |
| `[AVOID]` | obstacle distance, scan results, line reacquisition time |
| `[LINE]` | the three IR channel states and the chosen action |

---

## Wiring

- [docs/connections.md](docs/connections.md) — pin-by-pin wiring
- [docs/pin_mapping.md](docs/pin_mapping.md) — GPIO map and the motor channel convention

Note that the firmware's "left" channel is L298N Motor B (IN3, IN4, ENB)
and the firmware's "right" channel is Motor A (IN1, IN2, ENA).

---

## Tuning

Edit in `receiver/receiver.ino`:

    #define BASE_SPEED    85   // straight line speed in auto
    #define SOFT_OUTER   105   // outer wheel on a gentle curve
    #define SOFT_INNER    45   // inner wheel on a gentle curve
    #define OBSTACLE_DIST 20   // cm, triggers avoidance
    #define CLEAR_DIST    28   // cm, side considered clear
    #define LEFT_BIAS     15   // trim applied to the left channel
    #define RIGHT_BOOST   40   // manual-mode trim on the right channel

---

## Project Structure

    LoRaBot/
    ├── README.md
    ├── LICENSE
    ├── transmitter/
    │   └── transmitter.ino
    ├── receiver/
    │   └── receiver.ino
    └── docs/
        ├── connections.md
        └── pin_mapping.md

---

## Team

Built as part of an ECE group project, Amrita School of Engineering, Bengaluru.