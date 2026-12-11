# Wiring Connections

## TRANSMITTER (ESP32)

### LoRa SX1278
| LoRa Pin | ESP32 GPIO | Notes |
|---|---|---|
| VCC | 3.3V | NOT 5V — damages the module |
| GND | GND | |
| SCK | 18 | |
| MOSI | 23 | |
| MISO | 19 | |
| NSS/CS | 5 | |
| RST | 15 | |
| DIO0 | 2 | |

### Joystick Module
| Joystick | ESP32 GPIO |
|---|---|
| VCC | 3.3V |
| GND | GND |
| VRX | 34 |
| VRY | 35 |
| SW | 25 |

---

## RECEIVER (ESP32)

### LoRa SX1278
Identical to the transmitter wiring above. VCC is 3.3V, not 5V.

### L298N Motor Driver
Firmware "left" is Motor B. Firmware "right" is Motor A.

| L298N | ESP32 GPIO | Firmware channel |
|---|---|---|
| IN1 | 27 | right, direction A |
| IN2 | 26 | right, direction B |
| ENA | 14 | right PWM — remove jumper |
| IN3 | 25 | left, direction A |
| IN4 | 33 | left, direction B |
| ENB | 32 | left PWM — remove jumper |
| 12V | Battery + | 7.4V, 2x 18650 in series |
| GND | Battery minus and ESP32 GND | single common ground |
| 5V out | ESP32 VIN | also feeds IR array and servo |

No separate buck converter is fitted. The L298N onboard 5V regulator
supplies the ESP32, the IR array and the servo.

### IR Sensor Array
| Firmware input | ESP32 GPIO |
|---|---|
| left (S3) | 4 |
| centre (S4) | 22 |
| right (S5) | 13 |
| VCC | 5V |
| GND | GND |

Three working channels of the five-channel module are used. The
remaining channels produced no valid output and are left unconnected.
Which physical board positions the working channels occupy has not
been verified — do not assume S1 and S2 specifically.

Black tape = LOW = 0. Light floor = HIGH = 1.

### HC-SR04 Ultrasonic (mounted on the servo horn)
| HC-SR04 | ESP32 GPIO | Notes |
|---|---|---|
| VCC | 5V | |
| GND | GND | |
| TRIG | 16 | output |
| ECHO | 17 | input — divider required |

ECHO level shift, 5V down to 3.3V:

    HC-SR04 ECHO ---[1k]---+--- ESP32 GPIO17
                           |
                         [2k]
                           |
                          GND

### Servo SG90
| Servo | ESP32 GPIO | Notes |
|---|---|---|
| Signal | 21 | PWM |
| VCC | 5V | from L298N regulator |
| GND | GND | |

Servo angles: LEFT = 140 deg, CENTRE = 90 deg, RIGHT = 40 deg.
The ultrasonic sensor rotates with the servo during obstacle scanning.

---

## Power Summary
| Rail | Source |
|---|---|
| Motors | 7.4V, 2x 18650 in series into L298N 12V |
| Receiver ESP32 | L298N 5V out into VIN |
| IR array and servo | L298N 5V out |
| LoRa modules | 3.3V from ESP32 regulator |
| Transmitter ESP32 | USB or 3.7V cell into VIN |