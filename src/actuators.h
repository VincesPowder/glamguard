//  actuators.h - Điều khiển quạt, LED, khóa  

#ifndef ACTUATORS_H
#define ACTUATORS_H

#include <Arduino.h>
#include <ESP32Servo.h>
#include "config.h"
#include "state.h"

// Cấu hình thiết bị
Servo lockServo;
#define LED_CH 8


// Khởi tạo và cấu hình relay, buzzer, servo
void actuatorsBegin() {
  // Khởi tạo relay, tắt quạt khi khởi động
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, RELAY_OFF);
  // Khởi tạo buzzer, tắt còi khi khởi động
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // Khởi tạo servo, đưa về vị trí mở khóa
  ESP32PWM::allocateTimer(0);
  lockServo.setPeriodHertz(50);
  lockServo.attach(PIN_SERVO, 500, 2400);
  lockServo.write(SERVO_OPEN);

  // Cấu hình PWM cho LED
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_LED, 5000, 8);
#else
  ledcSetup(LED_CH, 5000, 8);
  ledcAttachPin(PIN_LED, LED_CH);
#endif
}

// Điều khiển độ sáng LED bằng PWM
void ledWrite(uint8_t duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_LED, duty);
#else
  ledcWrite(LED_CH, duty);
#endif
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

// Cài đặt 4 chế độ sáng LED
// 0:tắt, 1:Low, 2:Medium, 3:High
void setLedMode(uint8_t m) {
  S.ledMode = m % 4;
  const uint8_t duty[4] = {0, 40, 130, 255};
  ledWrite(duty[S.ledMode]);
  S.statusDirty = true;
  Serial.printf("[LED] mode %d\n", S.ledMode);
}

// Điều khiển trạng thái khóa cửa
void setLock(bool lock) {
  S.locked = lock;
  lockServo.write(lock ? SERVO_LOCKED : SERVO_OPEN);
  S.statusDirty = true;
  Serial.printf("[LOCK] %s\n", lock ? "LOCKED" : "OPEN");
}

// Bật/tắt chế độ chống trộm
// Nút trên hộp chỉ bật, web cả bật/tăt
void setAntiTheft(bool on) {
  S.antiTheft = on;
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