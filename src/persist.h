//  persist.h

#ifndef PERSIST_H
#define PERSIST_H

#include <Arduino.h>
#include <Preferences.h>
#include "config.h"
#include "state.h"

// Trạng thái đọc lại từ flash khi khởi động
struct Persisted {
  bool locked = false; // Khóa hộp
  bool antiTheft = false; // Chống trộm
  bool fan = false; // Quạt
  uint8_t ledMode = 0; // Mức sáng LED
  uint8_t r = 255, g = 217, b = 166; // Màu LED
};

// Chỉ ghi khi giá trị khác giá trị đang lưu
static void saveBool(const char* key, bool v) {
  Preferences pf;
  pf.begin(PERSIST_NS, false);
  if (pf.getBool(key, !v) != v) pf.putBool(key, v);
  pf.end();
}

static void saveU32(const char* key, uint32_t v) {
  Preferences pf;
  pf.begin(PERSIST_NS, false);
  if (pf.getUInt(key, ~v) != v) pf.putUInt(key, v);
  pf.end();
}

// Đọc toàn bộ trạng thái đã lưu
static Persisted persistLoad() {
  Persisted p;
  Preferences pf;
  pf.begin(PERSIST_NS, false);
  p.locked    = pf.getBool("locked", false);
  p.antiTheft = pf.getBool("anti", false);
  p.fan       = pf.getBool("fan", false);
  p.ledMode   = pf.getUInt("led", 0) % 4;
  uint32_t c  = pf.getUInt("color", (255UL << 16) | (217UL << 8) | 166UL);
  pf.end();
  p.r = (c >> 16) & 0xFF;
  p.g = (c >> 8) & 0xFF;
  p.b = c & 0xFF;
  // Chống trộm chỉ hợp lệ khi hộp đang khóa
  if (!p.locked) {
    p.antiTheft = false;
  }
  return p;
}

// Màu LED được ghi trễ: chờ người dùng ngừng kéo bánh xe màu
static bool colorPending = false;
static unsigned long colorChangedAt = 0;

static void persistColorLater() {
  colorPending = true;
  colorChangedAt = millis();
}

// Gọi trong loop()
void persistLoop() {
  if (colorPending && millis() - colorChangedAt >= PERSIST_COLOR_DELAY_MS) {
    colorPending = false;
    saveU32("color", ((uint32_t)S.ledR << 16) | ((uint32_t)S.ledG << 8) | S.ledB);
  }
}

#endif // PERSIST_H
