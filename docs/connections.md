# Wiring Connections

## TRANSMITTER

### LoRa SX1278
| LoRa Pin | ESP32 GPIO | Notes |
|---|---|---|
| VCC | 3.3V | Do not connect to 5V — module will be damaged |
| GND | GND | |
| SCK | 18 | |
| MOSI | 23 | |
| MISO | 19 | |
| NSS | 5 | |
| RST | 15 | |
| DIO0 | 2 | |

### Joystick Module
| Joystick Pin | ESP32 GPIO |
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
| VCC | 3.3V | Do not connect to 5V |
| GND | GND | |
| SCK | 18 | |
| MOSI | 23 | |
| MISO | 19 | |
| NSS | 5 | |
| RST | 15 | |
| DIO0 | 2 | |

### L298N Motor Driver
| L298N Pin | Connection | Notes |
|---|---|---|
| IN1 | ESP32 GPIO27 | Left motor direction |
| IN2 | ESP32 GPIO26 | Left motor direction |
| IN3 | ESP32 GPIO25 | Right motor direction |
| IN4 | ESP32 GPIO33 | Right motor direction |
| ENA | ESP32 GPIO14 | Left motor PWM |
| ENB | ESP32 GPIO32 | Right motor PWM |
| 12V | Battery positive | 7.4V LiPo |
| GND | Battery negative and ESP32 GND | Common ground required |
| 5V out | ESP32 VIN | Powers the ESP32 from motor battery |

### IR Sensor Array
| Sensor | GPIO | Status |
|---|---|---|
| S1 | 34 | Not used — hardware defect |
| S2 | 35 | Not used — hardware defect |
| S3 | 4 | Left sensor — active |
| S4 | 22 | Center sensor — active |
| S5 | 13 | Right sensor — active |
| VCC | 5V | |
| GND | GND | |

### HC-SR04 Ultrasonic Sensor
Mounted on top of the SG90 servo. The servo rotates to scan left and right during obstacle detection.

| HC-SR04 Pin | ESP32 GPIO | Notes |
|---|---|---|
| VCC | 5V | |
| GND | GND | |
| TRIG | 16 | Output pin |
| ECHO | 17 | Input — must use voltage divider |

#### Voltage Divider for ECHO Pin (5V to 3.3V)

The HC-SR04 ECHO pin outputs 5V which will damage the ESP32 GPIO. Use a resistor divider:

```
HC-SR04 ECHO ---[1k ohm]---+--- ESP32 GPIO17
                            |
                         [2k ohm]
                            |
                           GND
```

### SG90 Servo Motor
| Servo Pin | Connection | Notes |
|---|---|---|
| Signal | ESP32 GPIO21 | PWM output |
| VCC | 5V | From L298N 5V output |
| GND | GND | |

Servo angle positions used in code:
- LEFT = 140 degrees
- CENTER = 90 degrees
- RIGHT = 40 degrees

---

## Power Summary

| Component | Power Source |
|---|---|
| Transmitter ESP32 | USB cable or 3.7V LiPo via VIN pin |
| Receiver ESP32 | L298N 5V output pin or USB powerbank |
| DC Motors | 7.4V 2S LiPo connected to L298N 12V and GND |
| IR Sensor Array | 5V from L298N |
| SG90 Servo | 5V from L298N |
| LoRa modules (both) | 3.3V from ESP32 |
