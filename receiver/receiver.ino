#include <Arduino.h>
#include <ESP32Servo.h>
#include <SPI.h>
#include <LoRa.h>

// ═════════════════════════════════════════════════════════════
//  EXPERIMENT CONFIGURATION  — set these per run, log the values
// ═════════════════════════════════════════════════════════════
//  FAILSAFE_AUTO       1 = on link loss, continue autonomously (fail-operational)
//                      0 = on link loss, stop motors (fail-stop)
//  MANUAL_MODE_VALUE   packet mode field value that means MANUAL
//                      0 -> boots MANUAL   | 1 -> boots AUTONOMOUS
//  REQUIRE_FIRST_PKT   1 = stay stopped until the first valid frame ever arrives
//                      0 = run autonomously from power-on with no transmitter
#define FAILSAFE_AUTO        1
#define MANUAL_MODE_VALUE    1
#define REQUIRE_FIRST_PKT    1

// ── IR Sensors ────────────────────────────────────────────────
#define S3    4    // LEFT
#define S4   22    // CENTRE
#define S5   13    // RIGHT
#define BLACK  0   // LOW = black tape

// ── Motor Driver L298N ────────────────────────────────────────
#define IN1  27
#define IN2  26
#define IN3  25
#define IN4  33
#define ENA  14
#define ENB  32
#define PWM_FREQ  1000
#define PWM_RES      8

// ── Ultrasonic ────────────────────────────────────────────────
#define TRIG_PIN  16
#define ECHO_PIN  17

// ── Servo ─────────────────────────────────────────────────────
#define SERVO_PIN     21
#define SERVO_LEFT   140
#define SERVO_CENTRE  90
#define SERVO_RIGHT   40

Servo myServo;

// ── LoRa Pins ─────────────────────────────────────────────────
#define LORA_SCK   18
#define LORA_MOSI  23
#define LORA_MISO  19
#define LORA_NSS    5
#define LORA_RST   15
#define LORA_DIO0   2

// ── LoRa Settings ─────────────────────────────────────────────
#define LORA_FREQ     433E6
#define LORA_SF       10
#define LORA_BW       125E3
#define LORA_CR       5
#define LORA_SYNC     0xF3
#define LORA_TIMEOUT_MS  2000

// ── Speed ─────────────────────────────────────────────────────
#define LEFT_BIAS     15
#define BASE_SPEED    85
#define SOFT_OUTER   105
#define SOFT_INNER    45
#define SPIN_SPEED    80
#define AVOID_SPEED   75
#define SLOW_SPEED    65
#define MANUAL_MAX   220
#define RIGHT_BOOST   40

// ── Obstacle ──────────────────────────────────────────────────
#define OBSTACLE_DIST  20
#define CLEAR_DIST     28
#define AVOID_COOLDOWN_MS  2000

// ── Avoidance States ──────────────────────────────────────────
enum AvoidState {
  AVOID_IDLE,
  AVOID_BRAKE,
  AVOID_SCAN_LEFT,
  AVOID_SCAN_RIGHT,
  AVOID_SCAN_CENTRE,
  AVOID_TURN_AWAY,
  AVOID_BYPASS,
  AVOID_TURN_BACK,
  AVOID_RECONNECT,
  AVOID_REVERSE,
  AVOID_UTURN
};

// ── Globals ───────────────────────────────────────────────────
AvoidState    avoidState         = AVOID_IDLE;
unsigned long avoidTimer         = 0;
char          clearSide          = 'L';
bool          objectNear         = false;
long          leftScanDist       = 999;
long          rightScanDist      = 999;
long          triggerDist        = 0;
bool          avoidCooldown      = false;
unsigned long avoidCooldownTimer = 0;

int           joyX               = 0;
int           joyY               = 0;
unsigned long lastPacket         = 0;
bool          gotPacket          = false;
bool          manualMode         = false;

// ── Link-loss instrumentation ─────────────────────────────────
bool          linkWasDown        = false;
unsigned long linkLostAt         = 0;

// ═════════════════════════════════════════════════════════════
//  MOTORS
// ═════════════════════════════════════════════════════════════
void setMotorRaw(bool isLeft, int speed) {
  speed = constrain(speed, -255, 255);
  int pwm = abs(speed);
  if (isLeft) {
    digitalWrite(IN3, speed >= 0 ? LOW  : HIGH);
    digitalWrite(IN4, speed >= 0 ? HIGH : LOW);
    ledcWrite(ENB, pwm);
  } else {
    digitalWrite(IN1, speed >= 0 ? LOW  : HIGH);
    digitalWrite(IN2, speed >= 0 ? HIGH : LOW);
    ledcWrite(ENA, pwm);
  }
}

void setMotor(bool isLeft, int speed) {
  if (isLeft) {
    int biased = (speed > 0) ? speed - LEFT_BIAS :
                 (speed < 0) ? speed + LEFT_BIAS : 0;
    setMotorRaw(true, biased);
  } else {
    setMotorRaw(false, speed);
  }
}

void stopMotors()         { setMotor(true,  0); setMotor(false,  0); }
void driveForward(int s)  { setMotor(true,  s); setMotor(false,  s); }
void driveBackward(int s) { setMotor(true, -s); setMotor(false, -s); }
void spinLeft(int s)      { setMotor(true, -s); setMotor(false,  s); }
void spinRight(int s)     { setMotor(true,  s); setMotor(false, -s); }

// ═════════════════════════════════════════════════════════════
//  MANUAL
// ═════════════════════════════════════════════════════════════
void runManual() {
  int x = joyX;
  int y = joyY;
  if (abs(x) < 100) x = 0;
  if (abs(y) < 100) y = 0;

  int L = map(constrain(y + x, -1000, 1000),
              -1000, 1000, -MANUAL_MAX, MANUAL_MAX);
  int R = map(constrain(y - x, -1000, 1000),
              -1000, 1000, -MANUAL_MAX, MANUAL_MAX);

  if (L > 0) L = constrain(L - LEFT_BIAS,   0,  255);
  if (L < 0) L = constrain(L + LEFT_BIAS, -255,   0);
  if (R > 0) R = constrain(R + RIGHT_BOOST,  0,  255);
  if (R < 0) R = constrain(R - RIGHT_BOOST,-255,   0);

  setMotorRaw(true,  L);
  setMotorRaw(false, R);

  Serial.printf("[MANUAL] L:%d  R:%d\n", L, R);
}

// ═════════════════════════════════════════════════════════════
//  ULTRASONIC
// ═════════════════════════════════════════════════════════════
long getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long dur = pulseIn(ECHO_PIN, HIGH, 25000);
  return (dur == 0) ? 999 : dur / 58;
}

long getDistanceAvg() {
  long total = 0;
  for (int i = 0; i < 3; i++) { total += getDistance(); delay(10); }
  return total / 3;
}

// ═════════════════════════════════════════════════════════════
//  LINE VISIBLE
// ═════════════════════════════════════════════════════════════
bool lineVisible() {
  return (digitalRead(S3) == BLACK ||
          digitalRead(S4) == BLACK ||
          digitalRead(S5) == BLACK);
}

// ═════════════════════════════════════════════════════════════
//  AVOIDANCE STATE MACHINE
// ═════════════════════════════════════════════════════════════
bool runAvoidance(long frontDist) {
  switch (avoidState) {

    case AVOID_BRAKE:
      Serial.printf("[AVOID] Object %ld cm\n", triggerDist);
      stopMotors(); delay(150);
      myServo.write(SERVO_LEFT);
      avoidTimer = millis();
      avoidState = AVOID_SCAN_LEFT;
      break;

    case AVOID_SCAN_LEFT:
      if (millis() - avoidTimer < 400) break;
      leftScanDist = getDistanceAvg();
      Serial.printf("[SCAN] LEFT  = %ld cm\n", leftScanDist);
      myServo.write(SERVO_RIGHT);
      avoidTimer = millis();
      avoidState = AVOID_SCAN_RIGHT;
      break;

    case AVOID_SCAN_RIGHT:
      if (millis() - avoidTimer < 700) break;
      rightScanDist = getDistanceAvg();
      Serial.printf("[SCAN] RIGHT = %ld cm\n", rightScanDist);

      if (leftScanDist < CLEAR_DIST && rightScanDist < CLEAR_DIST) {
        Serial.println("[AVOID] Both blocked — reversing!");
        myServo.write(SERVO_CENTRE);
        stopMotors();
        avoidTimer = millis();
        avoidState = AVOID_REVERSE;
        break;
      }

      clearSide = (leftScanDist >= rightScanDist) ? 'L' : 'R';
      Serial.printf("[SCAN] Clearer: %c\n", clearSide);
      myServo.write(SERVO_CENTRE);
      avoidTimer = millis();
      avoidState = AVOID_SCAN_CENTRE;
      break;

    case AVOID_SCAN_CENTRE:
      if (millis() - avoidTimer < 300) break;
      avoidTimer = millis();
      avoidState = AVOID_TURN_AWAY;
      break;

    case AVOID_TURN_AWAY:
      if (clearSide == 'L') spinLeft(SPIN_SPEED);
      else                  spinRight(SPIN_SPEED);
      if (millis() - avoidTimer >= 430) {
        stopMotors();
        avoidTimer = millis();
        avoidState = AVOID_BYPASS;
        Serial.println("[AVOID] Bypassing...");
      }
      break;

    case AVOID_BYPASS:
      myServo.write(SERVO_CENTRE);
      driveForward(AVOID_SPEED);
      if (millis() - avoidTimer >= 1000) {
        stopMotors(); delay(200);
        avoidTimer = millis();
        avoidState = AVOID_TURN_BACK;
        Serial.println("[AVOID] Turning back...");
      }
      break;

    case AVOID_TURN_BACK:
      if (clearSide == 'L') spinRight(SPIN_SPEED);
      else                  spinLeft(SPIN_SPEED);
      if (millis() - avoidTimer >= 430) {
        stopMotors();
        avoidTimer = millis();
        avoidState = AVOID_RECONNECT;
        Serial.println("[AVOID] Finding line...");
      }
      break;

    case AVOID_RECONNECT: {
      driveForward(SLOW_SPEED);
      bool found   = lineVisible();
      bool timeout = (millis() - avoidTimer > 3000);
      if (found || timeout) {
        stopMotors();
        myServo.write(SERVO_CENTRE);
        avoidState         = AVOID_IDLE;
        objectNear         = false;
        triggerDist        = 0;
        leftScanDist       = 999;
        rightScanDist      = 999;
        avoidCooldown      = true;
        avoidCooldownTimer = millis();
        Serial.printf("[AVOID] %s  reacquire_ms=%lu\n",
                      found ? "Line found" : "Timeout",
                      millis() - avoidTimer);
        return true;
      }
      break;
    }

    case AVOID_REVERSE:
      driveBackward(AVOID_SPEED);
      if (millis() - avoidTimer >= 600) {
        stopMotors();
        avoidTimer = millis();
        avoidState = AVOID_UTURN;
      }
      break;

    case AVOID_UTURN:
      spinRight(SPIN_SPEED);
      if (millis() - avoidTimer >= 860) {
        stopMotors();
        avoidTimer = millis();
        avoidState = AVOID_RECONNECT;
      }
      break;

    default:
      avoidState = AVOID_IDLE;
      return true;
  }
  return false;
}

// ═════════════════════════════════════════════════════════════
//  LINE FOLLOWER
//  BLACK=0=LOW   S3=LEFT  S4=CENTRE  S5=RIGHT
//  S4 detected → straight (priority)
// ═════════════════════════════════════════════════════════════
void runLineFollower() {
  int s3 = (digitalRead(S3) == BLACK) ? 1 : 0;
  int s4 = (digitalRead(S4) == BLACK) ? 1 : 0;
  int s5 = (digitalRead(S5) == BLACK) ? 1 : 0;

  Serial.printf("[LINE] S3:%d S4:%d S5:%d  ", s3, s4, s5);

  // No tape → STOP
  if (s3 == 0 && s4 == 0 && s5 == 0) {
    stopMotors();
    Serial.println("STOP");
    return;
  }

  // Centre on tape → straight
  if (s4 == 1) {
    setMotor(true,  BASE_SPEED);
    setMotor(false, BASE_SPEED);
    Serial.println("STRAIGHT");
    return;
  }

  // Only S3 (left) sees tape → steer LEFT (left wheel slower)
  if (s3 == 1 && s5 == 0) {
    setMotor(true,  SOFT_INNER);
    setMotor(false, SOFT_OUTER);
    Serial.println("CORRECT LEFT");
    return;
  }

  // Only S5 (right) sees tape → steer RIGHT (right wheel slower)
  if (s5 == 1 && s3 == 0) {
    setMotor(true,  SOFT_OUTER);
    setMotor(false, SOFT_INNER);
    Serial.println("CORRECT RIGHT");
    return;
  }

  // Both outer → junction → straight
  if (s3 == 1 && s5 == 1) {
    setMotor(true,  BASE_SPEED);
    setMotor(false, BASE_SPEED);
    Serial.println("JUNCTION");
    return;
  }
}

// ═════════════════════════════════════════════════════════════
//  SETUP
// ═════════════════════════════════════════════════════════════
void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  ledcAttach(ENA, PWM_FREQ, PWM_RES);
  ledcAttach(ENB, PWM_FREQ, PWM_RES);
  stopMotors();

  pinMode(S3, INPUT);
  pinMode(S4, INPUT);
  pinMode(S5, INPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  myServo.attach(SERVO_PIN);
  myServo.write(SERVO_CENTRE);
  delay(300);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("[ERROR] LoRa init failed!");
    while (true) { delay(1000); }
  }

  LoRa.setSpreadingFactor(LORA_SF);
  LoRa.setSignalBandwidth(LORA_BW);
  LoRa.setCodingRate4(LORA_CR);
  LoRa.setSyncWord(LORA_SYNC);
  LoRa.enableCrc();

  Serial.println("=== LoRaBot RECEIVER READY ===");
  Serial.printf("[CFG] FAILSAFE_AUTO=%d  MANUAL_MODE_VALUE=%d  REQUIRE_FIRST_PKT=%d\n",
                FAILSAFE_AUTO, MANUAL_MODE_VALUE, REQUIRE_FIRST_PKT);
  Serial.println("Waiting for transmitter...");
  delay(3000);
}

// ═════════════════════════════════════════════════════════════
//  LOOP
// ═════════════════════════════════════════════════════════════
void loop() {
  // ── Receive LoRa ──────────────────────────────────────────
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String incoming = "";
    while (LoRa.available()) incoming += (char)LoRa.read();

    int c1 = incoming.indexOf(',');
    int c2 = incoming.indexOf(',', c1 + 1);

    if (c1 != -1 && c2 != -1) {
      joyX       = incoming.substring(0, c1).toInt();
      joyY       = incoming.substring(c1 + 1, c2).toInt();
      int mode   = incoming.substring(c2 + 1).toInt();
      manualMode = (mode == MANUAL_MODE_VALUE);
      lastPacket = millis();
      gotPacket  = true;
      Serial.printf("[RX] X:%d Y:%d MODE:%s RSSI:%d SNR:%.1f LEN:%d\n",
                    joyX, joyY,
                    manualMode ? "MANUAL" : "AUTO",
                    LoRa.packetRssi(), LoRa.packetSnr(), packetSize);
    }
  }

  // ── Link state evaluation ─────────────────────────────────
  bool linkDown = (!gotPacket || millis() - lastPacket > LORA_TIMEOUT_MS);

  if (linkDown && !linkWasDown) {
    linkWasDown = true;
    linkLostAt  = millis();
    Serial.printf("[LINKLOST] detect_ms_after_last_frame=%lu policy=%s\n",
                  gotPacket ? (linkLostAt - lastPacket) : 0UL,
                  FAILSAFE_AUTO ? "FAIL_OPERATIONAL" : "FAIL_STOP");
  }
  if (!linkDown && linkWasDown) {
    linkWasDown = false;
    Serial.printf("[LINKOK] outage_ms=%lu\n", millis() - linkLostAt);
  }

  if (linkDown) {
#if FAILSAFE_AUTO
  #if REQUIRE_FIRST_PKT
    if (!gotPacket) {
      stopMotors();
      myServo.write(SERVO_CENTRE);
      return;
    }
  #endif
    manualMode = false;          // hand over to autonomous patrol
#else
    stopMotors();                // fail-stop
    objectNear    = false;
    avoidState    = AVOID_IDLE;
    avoidCooldown = false;
    myServo.write(SERVO_CENTRE);
    return;
#endif
  }

  // ── MANUAL ────────────────────────────────────────────────
  if (manualMode) {
    if (objectNear) {
      objectNear    = false;
      avoidState    = AVOID_IDLE;
      avoidCooldown = false;
      myServo.write(SERVO_CENTRE);
    }
    runManual();
    return;
  }

  // ── AUTO ──────────────────────────────────────────────────
  if (objectNear) {
    runAvoidance(triggerDist);
    return;
  }

  if (avoidCooldown) {
    if (millis() - avoidCooldownTimer < AVOID_COOLDOWN_MS) {
      runLineFollower();
      delay(10);
      return;
    } else {
      avoidCooldown = false;
    }
  }

  long dist = getDistance();
  Serial.printf("[DIST] %ld cm\n", dist);

  if (dist > 0 && dist < OBSTACLE_DIST) {
    triggerDist = dist;
    objectNear  = true;
    avoidState  = AVOID_BRAKE;
    runAvoidance(triggerDist);
    return;
  }

  runLineFollower();
  delay(10);
}