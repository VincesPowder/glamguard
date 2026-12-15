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

Btn bFan(BTN_FAN);
Btn bLed(BTN_LED);
Btn bLock(BTN_LOCK);
Btn bAnti(BTN_ANTI);

// Khởi tạo hệ thống
void setup() {
  Serial.begin(115200);

  pinMode(BTN_FAN, INPUT_PULLUP);
  pinMode(BTN_LED, INPUT_PULLUP);
  pinMode(BTN_LOCK, INPUT_PULLUP);
  pinMode(BTN_ANTI, INPUT_PULLUP);

  sensorsBegin();
  actuatorsBegin();
  displayBegin();
  securityBegin();
  netBegin();

  sensorsRead();
  fanAutoUpdate();

  Serial.println("GlamGuard ready");
}

void loop() {
  static unsigned long tSensor = 0, tEnv = 0, tStat = 0;
  unsigned long now = millis();

  // Xử lý nút bấm
  if (readBtn(bFan) == 1) {
    fanManualSet(!S.fan);
    displayFanFeedback();
  }
  if (readBtn(bLed) == 1) {
    setLedMode(S.ledMode + 1);
    displayLedFeedback();
  }
  if (readBtn(bLock, LOCK_HOLD_MS) == 2) {
    if (S.antiTheft) {
      Serial.println("[LOCK] Bo qua: dang bat chong trom");
    } else {
      setLock(!S.locked);
      displayLockFeedback();
    }
  }
  if (readBtn(bAnti) == 1) {
#if ANTITHEFT_BTN_REQUIRES_LOCK
    if (!S.locked) {
      Serial.println("[ANTI] Tu choi: hop chua khoa");
      displayLockFirstFeedback();
    } else
#endif
    {
      if (!S.antiTheft) {
        setAntiTheft(true);
        displayAntiFeedback();
      } else {
        Serial.println("[ANTI] Da bat, chi tat duoc tren web");
        displayAntiNoOffFeedback();
      }
    }
  }

  // Đọc cảm biến và điều khiển quạt
  if (now - tSensor >= SENSOR_MS) {
    tSensor = now;
    sensorsRead();
    Serial.printf("[ENV] T=%.1f H=%.0f L=%d B=%d%%%s\n",
                  S.temp, S.hum, S.light, S.battPct, S.lowBatt ? " LOW" : "");
    fanAutoUpdate();
  }
  fanOverrideLoop();
  persistLoop();

  // Xử lý chống trộm, LCD và mạng
  securityLoop(publishAlert);
  displayLoop();
  netLoop();

  // Gửi dữ liệu MQTT
  if (mqtt.connected()) {
    if (now - tEnv > STATUS_PUB_MS) {
      tEnv = now;
      publishEnv();
    }
    // Gửi trạng thái khi thay đổi hoặc mỗi 60 giây
    if (S.statusDirty || now - tStat > 60000) {
      S.statusDirty = false;
      tStat = now;
      publishStatus();
    }
  }
}