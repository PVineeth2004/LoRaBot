# Pin Mapping

Firmware channel naming follows `receiver.ino`:

| Firmware name | L298N channel | Direction pins | Enable (PWM) |
|---|---|---|---|
| "left"  | Motor B (OUT3/OUT4) | IN3 = GPIO25, IN4 = GPIO33 | ENB = GPIO32 |
| "right" | Motor A (OUT1/OUT2) | IN1 = GPIO27, IN2 = GPIO26 | ENA = GPIO14 |

`LEFT_BIAS` is applied to the "left" channel (Motor B).
`RIGHT_BOOST` is applied to the "right" channel (Motor A), manual mode only.
Remove both ENA and ENB jumpers on the L298N so PWM reaches the enables.

---

## Transmitter ESP32
MAC: 20:E7:C8:AD:AD:74

| Signal | GPIO |
|---|---|
| LoRa SCK | 18 |
| LoRa MOSI | 23 |
| LoRa MISO | 19 |
| LoRa NSS | 5 |
| LoRa RST | 15 |
| LoRa DIO0 | 2 |
| Joystick VRX | 34 |
| Joystick VRY | 35 |
| Joystick SW | 25 |

---

## Receiver ESP32
MAC: 28:05:A5:26:95:CC

| Signal | GPIO | Notes |
|---|---|---|
| LoRa SCK | 18 | |
| LoRa MOSI | 23 | |
| LoRa MISO | 19 | |
| LoRa NSS | 5 | |
| LoRa RST | 15 | |
| LoRa DIO0 | 2 | |
| IN1 — right dir A | 27 | Motor A |
| IN2 — right dir B | 26 | Motor A |
| ENA — right PWM | 14 | jumper removed |
| IN3 — left dir A | 25 | Motor B |
| IN4 — left dir B | 33 | Motor B |
| ENB — left PWM | 32 | jumper removed |
| IR left (S3) | 4 | |
| IR centre (S4) | 22 | |
| IR right (S5) | 13 | |
| Ultrasonic TRIG | 16 | board label RX2 |
| Ultrasonic ECHO | 17 | board label TX2 — needs divider |
| Servo signal | 21 | |

---

## Notes

- IR array: three working channels are used as left / centre / right.
  The physical board positions of the working channels are not verified.
- Black tape = LOW = 0, light floor = HIGH = 1.
- Servo angles: LEFT = 140°, CENTRE = 90°, RIGHT = 40°.
- HC-SR04 ECHO is 5 V; use a 1 kΩ / 2 kΩ divider into GPIO17.