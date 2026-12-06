#pragma once
#include <Arduino.h>

struct State {
  float temp = 0, hum = 0;
  int light = 0, battPct = 100;
  bool fan = false, fanManual = false;
  bool locked = false, antiTheft = false, alarm = false;
  uint8_t ledMode = 0;          // 0 tắt, 1 Low, 2 Medium, 3 High
  unsigned long alarmStart = 0;
};
extern State S;
