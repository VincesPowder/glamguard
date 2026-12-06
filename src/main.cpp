// =====================================================================
//  GlamGuard – Hộp mỹ phẩm thông minh (ESP32) – Nhóm 05
//  main.cpp: khởi tạo và vòng lặp chính (không dùng delay chặn)
// =====================================================================
#include <Arduino.h>
#include "config.h"
#include "state.h"
State S;                         // biến trạng thái toàn cục (khai báo extern trong state.h)
#include "sensors.h"
#include "actuators.h"
#include "display.h"
#include "buttons.h"
#include "network.h"
#include "security.h"

Btn bFan(BTN_FAN), bLed(BTN_LED), bLock(BTN_LOCK), bAnti(BTN_ANTI);

void setup() {
  Serial.begin(115200);
  pinMode(BTN_FAN, INPUT_PULLUP);
  pinMode(BTN_LED, INPUT_PULLUP);
  pinMode(BTN_LOCK, INPUT_PULLUP);
  pinMode(BTN_ANTI, INPUT_PULLUP);

  sensorsBegin();
  actuatorsBegin();
  displayBegin();
  securityBegin();               // lấy trạng thái nút khóa ban đầu để phát hiện trộm
  netBegin();
  sensorsRead();                 // có số liệu ngay từ đầu (LCD, quạt tự động)
  fanAutoUpdate();
  Serial.println("GlamGuard ready");
}

void loop() {
  static unsigned long tSensor = 0, tEnv = 0, tStat = 0;
  static uint32_t lastSig = 0;
  unsigned long now = millis();

  // --- Nút bấm (CB4, CB7, CB8) ---
  if (readBtn(bFan) == 1) {                          // CB4: bấm 1 lần = đổi trạng thái quạt
    fanManualSet(!S.fan);
    displayFanFeedback();                            // CB3: FAN ON/OFF nhấp nháy 3 s
  }
  if (readBtn(bLed) == 1) {                          // CB7: tắt -> Low -> Medium -> High -> tắt
    setLedMode(S.ledMode + 1);
    displayLedFeedback();                            // CB3: trạng thái LED + chế độ nhấp nháy 3 s
  }
  if (readBtn(bLock, LOCK_HOLD_MS) == 2) {           // CB8: giữ 3 s để xoay móc chữ L khóa/mở khóa
    if (S.antiTheft) {
      // Chống trộm đang bật: lần nhấn này đã bị securityLoop coi là xâm nhập (NC3),
      // KHÔNG cho xoay khóa. Muốn mở hộp phải tắt chống trộm từ web.
      Serial.println("[LOCK] Bo qua: dang bat chong trom");
    } else {
      setLock(!S.locked);
      displayLockFeedback();                         // CB3: BOX LOCKED/UNLOCKED nhấp nháy 3 s
    }
  }
  if (readBtn(bAnti) == 1) {                         // NC3: nút bật chống trộm (chỉ bật, không tắt)
#if ANTITHEFT_BTN_REQUIRES_LOCK
    if (!S.locked) {                                 // chưa khóa hộp thì không bật được
      Serial.println("[ANTI] Tu choi: hop chua khoa");
      displayLockFirstFeedback();                    // CB3: LOCK BOX FIRST nhấp nháy 3 s
    } else
#endif
    {
      if (!S.antiTheft) setAntiTheft(true);
      displayAntiFeedback();                         // CB3: ANTI-THEFT ON nhấp nháy 3 s (mỗi lần bấm)
    }
  }

  // --- Đọc cảm biến + quạt tự động (NC1, NC2, NC5, NC6) ---
  if (now - tSensor >= SENSOR_MS) {
    tSensor = now;
    sensorsRead();
    Serial.printf("[ENV] T=%.1f H=%.0f L=%d B=%d%%%s\n",
                  S.temp, S.hum, S.light, S.battPct, S.lowBatt ? " LOW" : "");
    fanAutoUpdate();
  }
  fanOverrideLoop();                                 // hết 1 phút thủ công -> tự động hoạt động lại

  // --- Chống trộm + còi (NC3, NC4), LCD (CB3), mạng ---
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