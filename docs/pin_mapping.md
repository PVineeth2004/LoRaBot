# Pin Mapping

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
| ENA Left PWM | 14 | |
| IN1 | 27 | Left motor direction |
| IN2 | 26 | Left motor direction |
| IN3 | 25 | Right motor direction |
| IN4 | 33 | Right motor direction |
| ENB Right PWM | 32 | |
| IR S3 | 4 | Left sensor |
| IR S4 | 22 | Center sensor |
| IR S5 | 13 | Right sensor |
| Ultrasonic TRIG | 16 | RX2 pin used as GPIO |
| Ultrasonic ECHO | 17 | TX2 pin — requires voltage divider |
| Servo Signal | 21 | |

### IR Sensor Notes

S1 on GPIO34 and S2 on GPIO35 are not used due to hardware defect on the sensor array board.
S4 center sensor has highest priority in line following logic.
BLACK tape reads LOW (0). WHITE floor reads HIGH (1).
