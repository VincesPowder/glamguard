#pragma once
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

void sensorsBegin() { dht.begin(); analogReadResolution(12); }

int batteryPercent(float v) {   // v = điện áp pin 2S thực tế
  // 2S Li-ion: 6.0V (hết) -> 8.4V (đầy). Xấp xỉ tuyến tính, đủ cho đồ án.
  return constrain((int)((v - 6.0f) / (8.4f - 6.0f) * 100), 0, 100);
}

void sensorsRead() {
  float t = dht.readTemperature(), h = dht.readHumidity();
  if (!isnan(t)) S.temp = t;           // DHT11 đôi khi đọc lỗi -> giữ giá trị cũ
  if (!isnan(h)) S.hum = h;

  // Module MS-CDS05: trị càng cao càng tối -> đảo lại thành % sáng
  S.light = map(analogRead(PIN_LDR), 0, 4095, 100, 0);

  // Trung bình 16 mẫu cho ADC bớt nhiễu
  long sum = 0;
  for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(PIN_BATT);
  float vAdc = (sum / 16.0f) / 1000.0f;
#ifdef SIM
  float vBatt = 6.0f + (vAdc / 3.3f) * 2.4f;       // sim: biến trở 0-3.3V -> pin 6.0-8.4V
#else
  float vBatt = vAdc * (100.0f + 47.0f) / 47.0f;   // mạch thật: chia áp 100k/47k
#endif
  S.battPct = batteryPercent(vBatt);
}