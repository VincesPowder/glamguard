#ifndef SECURITY_H
#define SECURITY_H

#include "actuators.h"

static bool tamperRaw = HIGH; // Trạng thái nút đọc được
static bool tamperStable = HIGH; // Trạng thái ổn định
static unsigned long tamperChangedAt = 0; // Thời điểm thay đổi

// Khởi tạo phát hiện xâm nhập
void securityBegin() {
  tamperRaw = tamperStable = digitalRead(BTN_LOCK);
  tamperChangedAt = millis();
}

// Kiểm tra xâm nhập và điều khiển còi
void securityLoop(void (*publishAlertFn)(const char*)) {
  unsigned long now = millis();

  // Chống rung nút nhấn
  bool raw = digitalRead(BTN_LOCK);
  if (raw != tamperRaw) { tamperRaw = raw; tamperChangedAt = now; }

  if (tamperRaw != tamperStable && (now - tamperChangedAt) >= TAMPER_DEBOUNCE_MS) {
    tamperStable = tamperRaw;

    // Phát hiện nhấn nút khi chống trộm bật
    if (tamperStable == LOW && S.antiTheft) {
      alarmOn();
      publishAlertFn("UNAUTHORIZED_OPEN");
    }
  }

  // Tự tắt còi sau thời gian cài đặt
  if (S.alarm && (now - S.alarmStart) >= BUZZER_MS) alarmOff();
}

#endif // SECURITY_H