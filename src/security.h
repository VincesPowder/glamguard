#pragma once
// =====================================================================
//  security.h – Phát hiện mở hộp trái phép (NC3) và còi tự tắt (NC4)
//
//  Nút khóa (BTN_LOCK, nối GND khi nhấn, INPUT_PULLUP) cũng là nút phát hiện trộm:
//  khi chế độ chống trộm ĐANG BẬT, chỉ cần có một lần NHẤN (bất kể giữ bao lâu)
//  là coi như có người can thiệp -> còi kêu + gửi cảnh báo lên web.
// =====================================================================
#include "actuators.h"

static bool tamperRaw = HIGH;              // giá trị đọc thô gần nhất của nút khóa
static bool tamperStable = HIGH;           // giá trị đã chống rung
static unsigned long tamperChangedAt = 0;  // lúc giá trị thô đổi lần cuối

// Gọi 1 lần trong setup() sau khi đã pinMode(BTN_LOCK, INPUT_PULLUP).
void securityBegin() {
  tamperRaw = tamperStable = digitalRead(BTN_LOCK);
  tamperChangedAt = millis();
}

// Gọi mỗi vòng lặp.
void securityLoop(void (*publishAlertFn)(const char*)) {
  unsigned long now = millis();

  // 1) Chống rung: chỉ chấp nhận trạng thái mới khi ổn định >= TAMPER_DEBOUNCE_MS
  bool raw = digitalRead(BTN_LOCK);
  if (raw != tamperRaw) { tamperRaw = raw; tamperChangedAt = now; }

  if (tamperRaw != tamperStable && (now - tamperChangedAt) >= TAMPER_DEBOUNCE_MS) {
    tamperStable = tamperRaw;
    // 2) NC3: cạnh xuống (vừa NHẤN) khi đang bật chống trộm -> phát hiện trộm
    if (tamperStable == LOW && S.antiTheft) {
      alarmOn();                               // NC4: còi kêu
      publishAlertFn("UNAUTHORIZED_OPEN");     // báo lên web qua MQTT
    }
  }

  // 3) NC4: còi tự tắt sau BUZZER_MS (lệnh dừng còi từ web xử lý ở network.h)
  if (S.alarm && (now - S.alarmStart) >= BUZZER_MS) alarmOff();
}