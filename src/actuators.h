#pragma once
#include <Arduino.h>
#include <ESP32Servo.h>
#include "config.h"
#include "state.h"

Servo lockServo;
#define LED_CH 8   // kênh LEDC riêng, tránh trùng kênh với ESP32Servo (dùng kênh 0)

void actuatorsBegin() {
  pinMode(PIN_RELAY, OUTPUT);  digitalWrite(PIN_RELAY, HIGH);  // HIGH = relay nhả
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

void setFan(bool on) {
  S.fan = on;
  digitalWrite(PIN_RELAY, on ? LOW : HIGH);
  Serial.printf("[FAN] %s\n", on ? "ON" : "OFF");
}

void setLedMode(uint8_t m) {
  S.ledMode = m % 4;
  const uint8_t duty[4] = {0, 40, 130, 255};
  ledWrite(duty[S.ledMode]);
  Serial.printf("[LED] mode %d\n", S.ledMode);
}

void setLock(bool lock) {
  S.locked = lock;
  lockServo.write(lock ? SERVO_LOCKED : SERVO_OPEN);
  Serial.printf("[LOCK] %s\n", lock ? "LOCKED" : "OPEN");
}

void alarmOn()  { S.alarm = true;  S.alarmStart = millis(); digitalWrite(PIN_BUZZER, HIGH); Serial.println("[ALARM] ON"); }
void alarmOff() { S.alarm = false; digitalWrite(PIN_BUZZER, LOW);  Serial.println("[ALARM] OFF"); }
