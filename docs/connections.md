# Wiring Connections

## TRANSMITTER

### LoRa SX1278
| LoRa Pin | ESP32 GPIO | Notes |
|---|---|---|
| VCC | 3.3V | NOT 5V — damages module |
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

## RECEIVER

### LoRa SX1278
| LoRa Pin | ESP32 GPIO | Notes |
|---|---|---|
| VCC | 3.3V | NOT 5V |
| GND | GND | |
| SCK | 18 | |
| MOSI | 23 | |
| MISO | 19 | |
| NSS/CS | 5 | |
| RST | 15 | |
| DIO0 | 2 | |

### L298N Motor Driver
| L298N | ESP32 GPIO | Notes |
|---|---|---|
| IN1 | 27 | Left motor dir A |
| IN2 | 26 | Left motor dir B |
| IN3 | 25 | Right motor dir A |
| IN4 | 33 | Right motor dir B |
| ENA | 14 | Left motor PWM — remove jumper |
| ENB | 32 | Right motor PWM — remove jumper |
| 12V | Battery + | 7.4V LiPo |
| GND | Battery - + ESP32 GND | Common ground |
| 5V out | ESP32 VIN | Powers ESP32 |

### IR Sensor Array (5-channel)
| Sensor | GPIO | Status |
|---|---|---|
| S1 | 34 | NOT USED — hardware defect |
| S2 | 35 | NOT USED — hardware defect |
| S3 | 4 | LEFT ✅ |
| S4 | 22 | CENTRE ✅ |
| S5 | 13 | RIGHT ✅ |
| VCC | 5V | |
| GND | GND | |

> BLACK tape = LOW = 0 | WHITE floor = HIGH = 1

### HC-SR04 Ultrasonic (mounted ON servo)
| HC-SR04 | ESP32 GPIO | Notes |
|---|---|---|
| VCC | 5V | |
| GND | GND | |
| TRIG | 16 (RX2) | OUTPUT |
| ECHO | 17 (TX2) | INPUT — use voltage divider |

#### Voltage Divider for ECHO (5V → 3.3V)
```
HC-SR04 ECHO ──[1kΩ]──┬── ESP32 GPIO17
                       |
                     [2kΩ]
                       |
                      GND
```

### Servo SG90
| Servo | GPIO | Notes |
|---|---|---|
| Signal | 21 | PWM |
| VCC | 5V | |
| GND | GND | |

> Servo positions: LEFT=140°  CENTRE=90°  RIGHT=40°
> Ultrasonic sits on top of servo — rotates to scan during obstacle avoidance

---

## Power Summary
| Component | Source |
|---|---|
| Transmitter ESP32 | USB or 3.7V LiPo → VIN |
| Receiver ESP32 | L298N 5V output |
| Motors | 7.4V 2S LiPo → L298N 12V pin |
| IR sensors | 5V from L298N |
| Servo | 5V from L298N |
| LoRa modules | 3.3V from ESP32 |
