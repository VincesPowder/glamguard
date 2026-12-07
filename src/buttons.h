#ifndef BUTTONS_H
#define BUTTONS_H

#include <Arduino.h>

// Cấu trúc lưu trạng thái nút nhấn
struct Btn {
  uint8_t pin; // Chân GPIO của nút
  bool last = HIGH; // Trạng thái trước đó
  unsigned long t = 0; // Thời điểm đổi trạng thái
  unsigned long pressAt = 0; // Thời điểm nhấn nút
  bool fired = false; // Cờ nhấn giữ

  explicit Btn(uint8_t p) : pin(p) {} // Khởi tạo nút với chân GPIO
};

// Đọc nút nhấn
// 0:không có, 1:nhấn ngắn, 2:nhấn giữ
int readBtn(Btn &b, unsigned long holdMs = 0) {
  bool cur = digitalRead(b.pin);
  unsigned long now = millis();

  if (cur != b.last && now - b.t > 30) {
    b.t = now;
    b.last = cur;

    if (cur == LOW) {
      b.pressAt = now;
      b.fired = false;
    } else if (!b.fired && (holdMs == 0 || (now - b.pressAt) < holdMs)) {
      return holdMs == 0 ? 1 : 0;
    }
  }

  if (holdMs && cur == LOW && !b.fired && now - b.pressAt >= holdMs) {
    b.fired = true;
    return 2;
  }

  return 0;
}

#endif // BUTTONS_H