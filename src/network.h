#pragma once
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "secrets.h"
#include "config.h"
#include "state.h"
#include "actuators.h"

WiFiClient wifi; PubSubClient mqtt(wifi);

void onMsg(char* topic, byte* p, unsigned int len) {
  String msg; for (unsigned i = 0; i < len; i++) msg += (char)p[i];
  String t = topic;
  if (t == T_CMD_FAN)         { S.fanManual = true; setFan(msg == "ON"); }
  else if (t == T_CMD_ANTI)   { S.antiTheft = (msg == "ON"); }
  else if (t == T_CMD_BUZZ)   { alarmOff(); }
  else if (t == T_CMD_UNLOCK) { setLock(false); }
}

void netBegin() {
  mqtt.setBufferSize(512);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMsg);
}

void netLoop() {
  if (WiFi.status() != WL_CONNECTED) return;          // không chặn: hộp vẫn chạy offline
  if (!mqtt.connected()) {
    static unsigned long last = 0;
    if (millis() - last < 5000) return;
    last = millis();
    String id = "glamguard-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    if (mqtt.connect(id.c_str())) {
      mqtt.subscribe("glamguard/cmd/#");
      Serial.println("[MQTT] connected");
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
  JsonDocument d;
  d["fan"] = S.fan; d["locked"] = S.locked; d["antitheft"] = S.antiTheft;
  d["led"] = S.ledMode; d["alarm"] = S.alarm;
  char buf[160]; serializeJson(d, buf);
  mqtt.publish(T_STATUS, buf, true);                  // retained: web mở lên là thấy ngay
}
void publishAlert(const char* type) { mqtt.publish(T_ALERT, type); }