#pragma once
#include <Arduino.h>

struct Btn {
  uint8_t pin;
  bool last = HIGH;
  unsigned long t = 0, pressAt = 0;
  bool fired = false;
  explicit Btn(uint8_t p) : pin(p) {}
};

// Trả về: 0 không có, 1 nhấn ngắn (khi thả), 2 nhấn giữ >= holdMs
int readBtn(Btn &b, unsigned long holdMs = 0) {
  bool cur = digitalRead(b.pin);
  unsigned long now = millis();
  if (cur != b.last && now - b.t > 30) {                 // debounce 30 ms
    b.t = now; b.last = cur;
    if (cur == LOW) { b.pressAt = now; b.fired = false; }
    else if (!b.fired && (holdMs == 0 || (now - b.pressAt) < holdMs)) {
      return holdMs == 0 ? 1 : 0;                        // nút có nhấn giữ thì thả ra không tính nhấn ngắn
    }
  }
  if (holdMs && cur == LOW && !b.fired && now - b.pressAt >= holdMs) {
    b.fired = true; return 2;
  }
  return 0;
}
