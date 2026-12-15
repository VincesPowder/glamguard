//  actuators.h - Điều khiển quạt, LED, khóa

#ifndef ACTUATORS_H
#define ACTUATORS_H

#include <Arduino.h>
#include <ESP32Servo.h>
#include <Adafruit_NeoPixel.h>
#include "config.h"
#include "state.h"
#include "persist.h"

// Cấu hình thiết bị
Servo lockServo;
#define LED_COUNT 30   // đếm lại số LED thật trên dải
Adafruit_NeoPixel strip(LED_COUNT, PIN_LED, NEO_GRB + NEO_KHZ800);


void applyLed();
void fanManualSet(bool on);

// Khởi tạo và cấu hình relay, buzzer, servo, dải LED
void actuatorsBegin() {
  // Khôi phục trạng thái đã lưu trong flash.
  Persisted P = persistLoad();

  // Khởi tạo relay, tắt quạt khi khởi động
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, RELAY_OFF);
  // Khởi tạo buzzer, tắt còi khi khởi động
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // Khởi tạo servo, đưa về đúng vị trí khóa/mở như trước khi mất điện
  ESP32PWM::allocateTimer(0);
  lockServo.setPeriodHertz(50);
  lockServo.attach(PIN_SERVO, 500, 2400);
  S.locked = P.locked;
  lockServo.write(S.locked ? SERVO_LOCKED : SERVO_OPEN);

  // Chống trộm chỉ khôi phục khi hộp đang khóa.

  S.antiTheft = P.locked && P.antiTheft;

  // Khởi tạo dải LED, khôi phục màu và mức sáng
  strip.begin();
  S.ledR = P.r; S.ledG = P.g; S.ledB = P.b;
  S.ledMode = P.ledMode;
  applyLed();

  // Khôi phục trạng thái quạt nếu trước đó được bật thủ công.
  if (P.fan) {
    fanManualSet(true);
  }
  // Đánh dấu trạng thái cần cập nhật và in thông tin khởi động
  S.statusDirty = true;
  Serial.printf("[BOOT] locked=%d anti=%d fan=%d led=%d color=%02X%02X%02X\n",
                S.locked, S.antiTheft, S.fan, S.ledMode, S.ledR, S.ledG, S.ledB);
}

// Bật/tắt relay quạt
void setFan(bool on) {
  S.fan = on;
  digitalWrite(PIN_RELAY, on ? RELAY_ON : RELAY_OFF);
  S.statusDirty = true;
  Serial.printf("[FAN] %s\n", on ? "ON" : "OFF");
}

// Điều khiển quạt thủ công
void fanManualSet(bool on) {
  S.fanManual = true;
  S.fanManualAt = millis();
  setFan(on);
  saveBool("fan", on);
}

// Tự động điều khiển quạt
void fanAutoUpdate() {
  if (S.fanManual)
    return;
  bool tooHot = S.temp >= TEMP_ON;
  bool cool   = S.temp <= TEMP_OFF;
#if FAN_AUTO_USE_HUMIDITY
  tooHot = tooHot || (S.hum >= HUM_MAX);
  cool   = cool && (S.hum < HUM_MAX - 5);
#endif
  if (tooHot) {
    if (!S.fan)
      setFan(true);
  } else if (cool) {
    if (S.fan)
      setFan(false);
  }
}

// Hết ghi đè thủ công, chuyển quạt về tự động.
void fanOverrideLoop() {
  if (S.fanManual && (millis() - S.fanManualAt >= FAN_MANUAL_OVERRIDE_MS)) {
    S.fanManual = false;
    Serial.println("[FAN] Het thoi gian thu cong -> chuyen sang tu dong");
    fanAutoUpdate();
  }
}

// Cập nhật độ sáng LED theo chế độ và màu RGB đã chọn.
void applyLed() {
  const uint8_t level[4] = {0, 40, 100, 180};
  uint16_t lv = level[S.ledMode % 4];
  strip.fill(strip.Color(S.ledR * lv / 255, S.ledG * lv / 255, S.ledB * lv / 255));
  strip.show();
}

// Cài đặt 4 chế độ sáng LED
void setLedMode(uint8_t m) {
  S.ledMode = m % 4;
  applyLed();
  saveU32("led", S.ledMode);
  S.statusDirty = true;
  Serial.printf("[LED] mode %d\n", S.ledMode);
}

// Phân tích chuỗi màu "RRGGBB" hoặc "#RRGGBB"
static bool parseHex6(const char* s, uint8_t &r, uint8_t &g, uint8_t &b) {
  if (*s == '#') s++;
  if (strlen(s) != 6) return false;
  uint32_t v = 0;
  for (int i = 0; i < 6; i++) {
    char c = s[i];
    uint8_t d;
    if (c >= '0' && c <= '9') d = c - '0';
    else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
    else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
    else return false;
    v = (v << 4) | d;
  }
  r = (v >> 16) & 0xFF; g = (v >> 8) & 0xFF; b = v & 0xFF;
  return true;
}

// Đổi màu LED
void setLedColor(uint8_t r, uint8_t g, uint8_t b) {
  S.ledR = r; S.ledG = g; S.ledB = b;
  applyLed();
  persistColorLater();
  S.statusDirty = true;
  Serial.printf("[LED] color %02X%02X%02X\n", r, g, b);
}

// Điều khiển trạng thái khóa cửa
void setLock(bool lock) {
  S.locked = lock;
  lockServo.write(lock ? SERVO_LOCKED : SERVO_OPEN);
  saveBool("locked", lock);
  S.statusDirty = true;
  Serial.printf("[LOCK] %s\n", lock ? "LOCKED" : "OPEN");
}

// Bật/tắt chế độ chống trộm
// Nút trên hộp chỉ bật, web cả bật/tắt
void setAntiTheft(bool on) {
  S.antiTheft = on;
  saveBool("anti", on);
  S.statusDirty = true;
  Serial.printf("[ANTI] %s\n", on ? "ON" : "OFF");
}

// Bật còi báo động
void alarmOn() {
  S.alarm = true; S.alarmStart = millis(); S.statusDirty = true;
  digitalWrite(PIN_BUZZER, HIGH);
  Serial.println("[ALARM] ON");
}

// Tắt còi báo động.
void alarmOff() {
  S.alarm = false; S.statusDirty = true;
  digitalWrite(PIN_BUZZER, LOW);
  Serial.println("[ALARM] OFF");
}

#endif // ACTUATORS_H