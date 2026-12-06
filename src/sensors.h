#pragma once
// =====================================================================
//  sensors.h – Đọc DHT, cảm biến ánh sáng và điện áp pin (NC1, NC5, NC6)
// =====================================================================
#include <Arduino.h>
#include <DHT.h>
#include "config.h"
#include "state.h"

// Wokwi chỉ có DHT22; phần cứng thật dùng DHT11.
// -DSIM được bật trong platformio.ini (môi trường esp32dev).
#ifdef SIM
  #define DHT_TYPE DHT22
#else
  #define DHT_TYPE DHT11
#endif
DHT dht(PIN_DHT, DHT_TYPE);

void sensorsBegin() {
  dht.begin();
  analogReadResolution(12);   // ADC 12 bit: 0-4095
}

// Đổi điện áp pin 2S (6.0 V -> 8.4 V) sang phần trăm. Xấp xỉ tuyến tính.
int batteryPercent(float v) {
  float pct = (v - BATT_V_EMPTY) / (BATT_V_FULL - BATT_V_EMPTY) * 100.0f;
  return constrain((int)pct, 0, 100);
}

void sensorsRead() {
  // --- DHT: nếu đọc lỗi (NaN) thì giữ giá trị cũ ---
  float t = dht.readTemperature(), h = dht.readHumidity();
  if (!isnan(t)) S.temp = t;
  if (!isnan(h)) S.hum = h;

  // --- Ánh sáng MS-CDS05: lấy trung bình 8 mẫu cho đỡ nhiễu ---
  long accLdr = 0;
  for (int i = 0; i < 8; i++) accLdr += analogRead(PIN_LDR);
  int rawLdr = (int)(accLdr / 8);
#if LDR_HIGH_MEANS_DARK
  S.light = map(rawLdr, 0, 4095, 100, 0);   // trị càng cao càng tối -> đảo lại thành % sáng
#else
  S.light = map(rawLdr, 0, 4095, 0, 100);
#endif
  S.light = constrain(S.light, 0, 100);

  // --- Pin: trung bình 16 mẫu (mV đã hiệu chuẩn) ---
  long sum = 0;
  for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(PIN_BATT);
  float vAdc = (sum / 16.0f) / 1000.0f;
#ifdef SIM
  float vBatt = BATT_V_EMPTY + (vAdc / 3.3f) * (BATT_V_FULL - BATT_V_EMPTY);  // sim: biến trở 0-3.3 V -> 6.0-8.4 V
#else
  float vBatt = vAdc * (BATT_R1 + BATT_R2) / BATT_R2;   // mạch thật: chia áp 100k/47k
#endif
  S.battPct = batteryPercent(vBatt);

  // --- NC6: cờ pin yếu có trễ (vào khi < BATT_LOW_PCT, ra khi >= BATT_LOW_CLEAR_PCT) ---
  if (!S.lowBatt && S.battPct < BATT_LOW_PCT) {
    S.lowBatt = true;
  } else if (S.lowBatt && S.battPct >= BATT_LOW_CLEAR_PCT) {
    S.lowBatt = false;
  }
}