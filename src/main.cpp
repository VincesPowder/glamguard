#include <Arduino.h>
#include "config.h"
#include "state.h"
State S;
#include "sensors.h"
#include "actuators.h"
#include "display.h"
#include "buttons.h"
#include "network.h"
#include "security.h"

Btn bFan(BTN_FAN), bLed(BTN_LED), bLock(BTN_LOCK);

void setup() {
  Serial.begin(115200);
  pinMode(BTN_FAN, INPUT_PULLUP); pinMode(BTN_LED, INPUT_PULLUP);
  pinMode(BTN_LOCK, INPUT_PULLUP); pinMode(BTN_LID, INPUT_PULLUP);
  sensorsBegin(); actuatorsBegin(); displayBegin(); netBegin();
  sensorsRead();                       // có số liệu ngay từ đầu
  Serial.println("GlamGuard ready");
}

void loop() {
  static unsigned long tSensor = 0, tEnv = 0, tStat = 0;
  static uint32_t lastSig = 0;
  unsigned long now = millis();

  // --- Nút (CB4, CB7, CB8) ---
  // Không gọi publishStatus() ở đây nữa: phần gửi MQTT cuối loop() tự phát hiện thay đổi
  if (readBtn(bFan) == 1) { S.fanManual = true; setFan(!S.fan); }
  if (readBtn(bLed) == 1) { setLedMode(S.ledMode + 1); }
  if (readBtn(bLock, LOCK_HOLD_MS) == 2) { setLock(!S.locked); }

  // --- Cảm biến + quạt tự động (NC1, NC2) ---
  if (now - tSensor > 2000) {
    tSensor = now; sensorsRead();
    Serial.printf("[ENV] T=%.1f H=%.0f L=%d B=%d%%\n", S.temp, S.hum, S.light, S.battPct);
    if (!S.fanManual) {                                   // thủ công thì không ghi đè
      if (S.temp >= TEMP_ON || S.hum >= HUM_MAX) { if (!S.fan) setFan(true); }
      else if (S.temp <= TEMP_OFF && S.hum < HUM_MAX - 5) { if (S.fan) setFan(false); }
    }
  }

  securityLoop(publishAlert);
  displayLoop();
  netLoop();

  // --- Gửi MQTT tiết kiệm hạn mức ---
  if (mqtt.connected()) {
    if (now - tEnv > 10000) { tEnv = now; publishEnv(); }          // dữ liệu mỗi 10 giây
    uint32_t sig = (uint32_t)S.fan | ((uint32_t)S.locked << 1) | ((uint32_t)S.antiTheft << 2)
                 | ((uint32_t)S.alarm << 3) | ((uint32_t)S.ledMode << 4);
    if (sig != lastSig || now - tStat > 60000) {                   // trạng thái: khi đổi, hoặc mỗi 60 giây
      lastSig = sig; tStat = now; publishStatus();
    }
  }
}