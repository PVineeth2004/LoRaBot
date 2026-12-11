#include <SPI.h>
#include <LoRa.h>

#define LORA_SCK   18
#define LORA_MOSI  23
#define LORA_MISO  19
#define LORA_NSS    5
#define LORA_RST   15
#define LORA_DIO0   2

#define JOY_VRX    34
#define JOY_VRY    35
#define JOY_SW     25

#define LORA_FREQ   433E6
#define LORA_SF     10
#define LORA_BW     125E3
#define LORA_CR     5
#define LORA_TX_PWR 20
#define LORA_SYNC   0xF3

#define JOY_CENTER  2048
#define DEADZONE     300
#define TX_INTERVAL   80
#define DEBOUNCE_MS  250

// Mode field encoding — MUST match MANUAL_MODE_VALUE in receiver.ino
//   0 = AUTONOMOUS   1 = MANUAL
// Boots with manualRequested = false, so the robot starts AUTONOMOUS
// and the joystick button claims manual authority.
#define MODE_MANUAL  1
#define MODE_AUTO    0

bool          manualRequested = false;
bool          lastBtnState    = HIGH;
unsigned long lastDebounce    = 0;
unsigned long lastTx          = 0;
unsigned long txCount         = 0;

int applyDeadzone(int raw) {
  int delta    = raw - JOY_CENTER;
  if (abs(delta) < DEADZONE) return 0;
  int sign     = (delta > 0) ? 1 : -1;
  int adjusted = abs(delta) - DEADZONE;
  int maxRange = JOY_CENTER - DEADZONE;
  return sign * constrain(map(adjusted, 0, maxRange, 0, 1000), 0, 1000);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(JOY_SW, INPUT_PULLUP);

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
  LoRa.setTxPower(LORA_TX_PWR);
  LoRa.enableCrc();

  Serial.println("=== LoRaBot TRANSMITTER ===");
  Serial.printf("[CFG] SF%d BW%dkHz CR4/%d PWR%ddBm  MODE_MANUAL=%d\n",
                LORA_SF, (int)(LORA_BW / 1000), LORA_CR, LORA_TX_PWR, MODE_MANUAL);
  Serial.println("[OK] Boots AUTONOMOUS — press joystick SW to claim MANUAL");
}

void loop() {
  unsigned long now = millis();

  bool btnNow = digitalRead(JOY_SW);
  if (btnNow == LOW && lastBtnState == HIGH) {
    if (now - lastDebounce > DEBOUNCE_MS) {
      manualRequested = !manualRequested;
      lastDebounce    = now;
      Serial.printf("[MODE] -> %s\n", manualRequested ? "MANUAL" : "AUTONOMOUS");
    }
  }
  lastBtnState = btnNow;

  if (now - lastTx < TX_INTERVAL) return;

  int x = applyDeadzone(analogRead(JOY_VRX));
  int y = applyDeadzone(analogRead(JOY_VRY));
  if (btnNow == LOW) { x = 0; y = 0; }

  String packet = String(x) + "," +
                  String(y) + "," +
                  String(manualRequested ? MODE_MANUAL : MODE_AUTO);

  unsigned long t0 = millis();
  LoRa.beginPacket();
  LoRa.print(packet);
  LoRa.endPacket();              // blocking — this is the air-time
  unsigned long airtime = millis() - t0;

  lastTx = millis();
  txCount++;

  Serial.printf("[TX] n=%lu X:%+5d Y:%+5d MODE:%s len=%d airtime_ms=%lu\n",
                txCount, x, y,
                manualRequested ? "MANUAL" : "AUTO",
                packet.length(), airtime);
}