#ifndef STATE_H
#define STATE_H

#include <Arduino.h>

struct State {
  float temp = 0; // Nhiệt độ
  float hum = 0; // Độ ẩm
  int light = 0; // Độ sáng
  int battPct = 100; // Pin

  // Trạng thái quạt
  bool fan = false;
  bool fanManual = false;
  unsigned long fanManualAt = 0;

  // Khóa và chống trộm
  bool locked = false;
  bool antiTheft = false;
  bool alarm = false;
  unsigned long alarmStart = 0;

  // Trạng thái pin yếu
  bool lowBatt = false;

  // Chế độ LED
  uint8_t ledMode = 0; // 0 tắt, 1 Low, 2 Medium, 3 High
  // Màu gốc của LED
  uint8_t ledR = 255, ledG = 217, ledB = 166;

  // Cờ cập nhật MQTT
  bool statusDirty = true;
};
extern State S;

#endif // STATE_H