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

bool          autoMode     = false;
bool          lastBtnState = HIGH;
unsigned long lastDebounce = 0;
unsigned long lastTx       = 0;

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
  Serial.println("[OK] Ready — press joystick SW to toggle MANUAL/AUTO");
}

void loop() {
  unsigned long now = millis();

  bool btnNow = digitalRead(JOY_SW);
  if (btnNow == LOW && lastBtnState == HIGH) {
    if (now - lastDebounce > DEBOUNCE_MS) {
      autoMode     = !autoMode;
      lastDebounce = now;
      Serial.println("==============================");
      Serial.printf("  MODE → %s\n", autoMode ? "AUTONOMOUS" : "MANUAL");
      Serial.println("==============================");
    }
  }
  lastBtnState = btnNow;

  if (now - lastTx < TX_INTERVAL) return;
  lastTx = now;

  int x = applyDeadzone(analogRead(JOY_VRX));
  int y = applyDeadzone(analogRead(JOY_VRY));
  if (btnNow == LOW) { x = 0; y = 0; }

  // 1 = AUTO, 0 = MANUAL
  String packet = String(x) + "," +
                  String(y) + "," +
                  String(autoMode ? 1 : 0);

  LoRa.beginPacket();
  LoRa.print(packet);
  LoRa.endPacket();

  Serial.printf("[TX] X:%+5d  Y:%+5d  MODE:%s\n",
                x, y, autoMode ? "AUTO  " : "MANUAL");
}