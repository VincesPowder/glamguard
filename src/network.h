#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "secrets.h"
#include "config.h"
#include "state.h"
#include "actuators.h"

#if MQTT_PORT == 8883
  #include <WiFiClientSecure.h>
  #include "ca_cert.h"
  WiFiClientSecure netClient;
#else
  WiFiClient netClient;
#endif
PubSubClient mqtt(netClient);

void publishStatus();   // khai báo trước vì onMsg dùng

void onMsg(char* topic, byte* p, unsigned int len) {
  String msg; for (unsigned i = 0; i < len; i++) msg += (char)p[i];
  String t = topic;
  Serial.printf("[MQTT] rx %s = %s\n", topic, msg.c_str());
  if (t == T_CMD_FAN)         { S.fanManual = true; setFan(msg == "ON"); }
  else if (t == T_CMD_ANTI)   { S.antiTheft = (msg == "ON"); }
  else if (t == T_CMD_BUZZ)   { alarmOff(); }
  else if (t == T_CMD_UNLOCK) { setLock(false); }
  publishStatus();          // báo lại trạng thái mới cho web
}

void netBegin() {
  WiFi.begin(WIFI_SSID, WIFI_PASS);
#if MQTT_PORT == 8883
  configTime(0, 0, "pool.ntp.org", "time.google.com");  // TLS cần giờ đúng
  netClient.setCACert(ROOT_CA);
  // netClient.setInsecure();   // chỉ bật tạm để dò lỗi, không để lại trong bản nộp
#endif
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMsg);
  mqtt.setBufferSize(512);
  mqtt.setKeepAlive(60);
}

void netLoop() {
  if (WiFi.status() != WL_CONNECTED) return;          // không chặn: hộp vẫn chạy offline
#if MQTT_PORT == 8883
  if (time(nullptr) < 1700000000) return;             // chờ đồng bộ giờ NTP
#endif
  if (!mqtt.connected()) {
    static unsigned long last = 0;
    if (last && millis() - last < 5000) return;
    last = millis();
    String id = "glamguard-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    Serial.printf("[MQTT] connecting %s:%d\n", MQTT_HOST, MQTT_PORT);
    if (mqtt.connect(id.c_str(), MQTT_USER, MQTT_PASS)) {
      mqtt.subscribe(T_CMD_ALL);
      Serial.println("[MQTT] connected");
      publishStatus();
    } else {
      Serial.printf("[MQTT] failed, state=%d\n", mqtt.state());
    }
    return;
  }
  mqtt.loop();
}

void publishEnv() {
  JsonDocument d;
  d["temp"] = S.temp; d["hum"] = S.hum; d["light"] = S.light; d["batt"] = S.battPct;
  char buf[160]; serializeJson(d, buf);
  mqtt.publish(T_ENV, buf);
}
void publishStatus() {
  if (!mqtt.connected()) return;
  JsonDocument d;
  d["fan"] = S.fan; d["locked"] = S.locked; d["antitheft"] = S.antiTheft;
  d["led"] = S.ledMode; d["alarm"] = S.alarm;
  char buf[160]; serializeJson(d, buf);
  mqtt.publish(T_STATUS, buf, true);                  // retained
}
void publishAlert(const char* type) {
  if (mqtt.connected()) mqtt.publish(T_ALERT, type);
}