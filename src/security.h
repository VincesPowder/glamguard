#pragma once
#include "actuators.h"

// Công tắc nối GND khi nắp đóng (INPUT_PULLUP): HIGH = nắp mở
bool lidOpen() { return digitalRead(BTN_LID) == HIGH; }

void securityLoop(void (*publishAlertFn)(const char*)) {
  static bool prevOpen = lidOpen();                       // lấy trạng thái thật lúc khởi động
  bool open = lidOpen();
  if (S.antiTheft && S.locked && open && !prevOpen) {     // cạnh lên = vừa bị mở
    alarmOn();
    publishAlertFn("UNAUTHORIZED_OPEN");
  }
  prevOpen = open;
  if (S.alarm && millis() - S.alarmStart > BUZZER_MS) alarmOff();   // tự tắt
}
