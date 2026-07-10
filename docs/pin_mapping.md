# Pin Mapping

## Transmitter ESP32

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

| Signal | GPIO | Notes |
|---|---|---|
| LoRa SCK | 18 | |
| LoRa MOSI | 23 | |
| LoRa MISO | 19 | |
| LoRa NSS | 5 | |
| LoRa RST | 15 | |
| LoRa DIO0 | 2 | |
| ENA Left PWM | 14 | Remove L298N jumper |
| IN1 Left dir | 27 | |
| IN2 Left dir | 26 | |
| IN3 Right dir | 25 | |
| IN4 Right dir | 33 | |
| ENB Right PWM | 32 | Remove L298N jumper |
| IR S3 LEFT | 4 | |
| IR S4 CENTRE | 22 | |
| IR S5 RIGHT | 13 | |
| Ultrasonic TRIG | 16 | RX2 label on board |
| Ultrasonic ECHO | 17 | TX2 label on board — voltage divider needed |
| Servo Signal | 21 | |
