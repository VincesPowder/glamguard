#pragma once
// =====================================================================
//  state.h – Trạng thái toàn hệ thống (dùng chung cho mọi module)
// =====================================================================
#include <Arduino.h>

struct State {
  // --- Số liệu cảm biến (NC1, NC5) ---
  float temp = 0, hum = 0;
  int light = 0;                 // 0-100 %
  int battPct = 100;             // 0-100 %

  // --- Quạt (CB4, NC2) ---
  bool fan = false;              // trạng thái relay quạt hiện tại
  bool fanManual = false;        // true = đang trong thời gian thủ công ghi đè tự động
  unsigned long fanManualAt = 0; // thời điểm bắt đầu ghi đè (millis)

  // --- Khóa & chống trộm (CB8, NC3, NC4) ---
  bool locked = false;
  bool antiTheft = false;
  bool alarm = false;
  unsigned long alarmStart = 0;

  // --- Cảnh báo pin yếu (NC6) ---
  bool lowBatt = false;

  // --- LED gương (CB7) ---
  uint8_t ledMode = 0;           // 0 tắt, 1 Low, 2 Medium, 3 High

  // --- Cờ báo trạng thái đã đổi, cần gửi lại lên MQTT (W4) ---
  bool statusDirty = true;
};
extern State S;