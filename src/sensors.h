#ifndef SENSORS_H
#define SENSORS_H

#include <Arduino.h>
#include <DHT.h>
#include "config.h"
#include "state.h"

#ifdef SIM
  #define DHT_TYPE DHT22
#else
  #define DHT_TYPE DHT11
#endif
DHT dht(PIN_DHT, DHT_TYPE);

// Khởi tạo cảm biến
void sensorsBegin() {
  dht.begin();
  analogReadResolution(12);
}

// Đổi điện áp pin thành phần trăm
int batteryPercent(float v) {
  float pct = (v - BATT_V_EMPTY) / (BATT_V_FULL - BATT_V_EMPTY) * 100.0f;
  return constrain((int)pct, 0, 100);
}

// Đọc và cập nhật dữ liệu cảm biến
void sensorsRead() {
  // Đọc nhiệt độ và độ ẩm
  float t = dht.readTemperature(), h = dht.readHumidity();
  if (!isnan(t)) S.temp = t;
  if (!isnan(h)) S.hum = h;

  // Đọc ánh sáng, lấy trung bình 8 mẫu
  long accLdr = 0;
  for (int i = 0; i < 8; i++) accLdr += analogRead(PIN_LDR);
  int rawLdr = (int)(accLdr / 8);
#if LDR_HIGH_MEANS_DARK
  S.light = map(rawLdr, 0, 4095, 100, 0);
#else
  S.light = map(rawLdr, 0, 4095, 0, 100);
#endif
  S.light = constrain(S.light, 0, 100);

  // Đọc điện áp pin, lấy trung bình 16 mẫu
  long sum = 0;
  for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(PIN_BATT);
  float vAdc = (sum / 16.0f) / 1000.0f;
#ifdef SIM
  float vBatt = BATT_V_EMPTY + (vAdc / 3.3f) * (BATT_V_FULL - BATT_V_EMPTY);
#else
  float vBatt = vAdc * (BATT_R1 + BATT_R2) / BATT_R2;
#endif
  S.battPct = batteryPercent(vBatt);

  // Cập nhật trạng thái pin yếu có độ trễ
  if (!S.lowBatt && S.battPct < BATT_LOW_PCT) {
    S.lowBatt = true;
  } else if (S.lowBatt && S.battPct >= BATT_LOW_CLEAR_PCT) {
    S.lowBatt = false;
  }
}

#endif // SENSORS_H