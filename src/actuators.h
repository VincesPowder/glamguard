#pragma once
// =====================================================================
//  actuators.h – Điều khiển quạt, LED, khóa servo, còi (CB4, CB7, CB8, NC2, NC4)
//  Mọi thay đổi trạng thái đều bật cờ S.statusDirty để main gửi lên MQTT (W4).
// =====================================================================
#include <Arduino.h>
#include <ESP32Servo.h>
#include "config.h"
#include "state.h"

Servo lockServo;
#define LED_CH 8   // kênh LEDC riêng, tránh trùng kênh với ESP32Servo (dùng kênh 0)

void actuatorsBegin() {
  pinMode(PIN_RELAY, OUTPUT);  digitalWrite(PIN_RELAY, RELAY_OFF);   // quạt tắt khi khởi động
  pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);

  ESP32PWM::allocateTimer(0);
  lockServo.setPeriodHertz(50);
  lockServo.attach(PIN_SERVO, 500, 2400);
  lockServo.write(SERVO_OPEN);

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_LED, 5000, 8);
#else
  ledcSetup(LED_CH, 5000, 8);
  ledcAttachPin(PIN_LED, LED_CH);
#endif
}

inline void ledWrite(uint8_t duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_LED, duty);
#else
  ledcWrite(LED_CH, duty);
#endif
}

// ---------------------------------------------------------------------
//  QUẠT (CB4 thủ công + NC2 tự động)
// ---------------------------------------------------------------------

// Bật/tắt relay quạt (dùng chung cho cả thủ công lẫn tự động).
void setFan(bool on) {
  S.fan = on;
  digitalWrite(PIN_RELAY, on ? RELAY_ON : RELAY_OFF);
  S.statusDirty = true;
  Serial.printf("[FAN] %s\n", on ? "ON" : "OFF");
}

// Điều khiển THỦ CÔNG (nút quạt hoặc lệnh web): ghi đè tự động trong FAN_MANUAL_OVERRIDE_MS.
void fanManualSet(bool on) {
  S.fanManual = true;
  S.fanManualAt = millis();
  setFan(on);
}

// NC2: chế độ tự động theo nhiệt độ (có hysteresis TEMP_OFF..TEMP_ON).
// Không làm gì khi đang trong thời gian thủ công ghi đè.
void fanAutoUpdate() {
  if (S.fanManual) return;
  bool tooHot = S.temp >= TEMP_ON;
  bool cool   = S.temp <= TEMP_OFF;
#if FAN_AUTO_USE_HUMIDITY
  tooHot = tooHot || (S.hum >= HUM_MAX);
  cool   = cool && (S.hum < HUM_MAX - 5);
#endif
  if (tooHot) { if (!S.fan) setFan(true); }
  else if (cool) { if (S.fan) setFan(false); }
  // Nằm giữa hai ngưỡng: giữ nguyên trạng thái hiện tại.
}

// Gọi mỗi vòng lặp: hết thời gian ghi đè thì trả quyền lại cho chế độ tự động.
void fanOverrideLoop() {
  if (S.fanManual && (millis() - S.fanManualAt >= FAN_MANUAL_OVERRIDE_MS)) {
    S.fanManual = false;
    Serial.println("[FAN] Het thoi gian thu cong -> chuyen sang tu dong");
    fanAutoUpdate();   // áp dụng ngay theo số liệu mới nhất
  }
}

// ---------------------------------------------------------------------
//  LED GƯƠNG (CB7): 0 tắt -> 1 Low -> 2 Medium -> 3 High -> 0 ...
// ---------------------------------------------------------------------
void setLedMode(uint8_t m) {
  S.ledMode = m % 4;
  const uint8_t duty[4] = {0, 40, 130, 255};
  ledWrite(duty[S.ledMode]);
  S.statusDirty = true;
  Serial.printf("[LED] mode %d\n", S.ledMode);
}

// ---------------------------------------------------------------------
//  KHÓA SERVO (CB8)
// ---------------------------------------------------------------------
void setLock(bool lock) {
  S.locked = lock;
  lockServo.write(lock ? SERVO_LOCKED : SERVO_OPEN);
  S.statusDirty = true;
  Serial.printf("[LOCK] %s\n", lock ? "LOCKED" : "OPEN");
}

// Bật/tắt chế độ chống trộm (NC3). Nút trên hộp chỉ gọi với true; web có thể gọi cả true/false.
void setAntiTheft(bool on) {
  S.antiTheft = on;
  S.statusDirty = true;
  Serial.printf("[ANTI] %s\n", on ? "ON" : "OFF");
}

// ---------------------------------------------------------------------
//  CÒI BÁO ĐỘNG (NC4) – còi chủ động (active buzzer): HIGH = kêu
// ---------------------------------------------------------------------
void alarmOn() {
  S.alarm = true; S.alarmStart = millis(); S.statusDirty = true;
  digitalWrite(PIN_BUZZER, HIGH);
  Serial.println("[ALARM] ON");
}
void alarmOff() {
  S.alarm = false; S.statusDirty = true;
  digitalWrite(PIN_BUZZER, LOW);
  Serial.println("[ALARM] OFF");
}