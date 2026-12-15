#ifndef NETWORK_H
#define NETWORK_H

// Wi-Fi và MQTT
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "secrets.h"
#include "config.h"
#include "state.h"
#include "actuators.h"
#include "display.h"

#if MQTT_PORT == 8883
  #include <WiFiClientSecure.h>
  #include "ca_cert.h"
  WiFiClientSecure netClient;
#else
  WiFiClient netClient;
#endif
PubSubClient mqtt(netClient);

void publishStatus();

// Nhận lệnh MQTT từ web
void onMsg(char* topic, byte* p, unsigned int len) {
  String msg;
  msg.reserve(len);
  for (unsigned int i = 0; i < len; i++) msg += (char)p[i];
  msg.trim();
  msg.toUpperCase();
  String t = topic;

  if (t == T_CMD_FAN) {
    fanManualSet(msg == "ON");
#if LCD_FEEDBACK_REMOTE_FAN
    displayFanFeedback();
#endif
  }
  else if (t == T_CMD_ANTI) {
    bool wantOn = (msg == "ON");
#if ANTITHEFT_BTN_REQUIRES_LOCK
    if (wantOn && !S.locked) {
      Serial.println("[ANTI] Tu choi lenh web: hop chua khoa");
      S.statusDirty = true;
    } else
#endif
    setAntiTheft(wantOn);
  }
  else if (t == T_CMD_BUZZ) {
    if (S.alarm) alarmOff();
  }
  else if (t == T_CMD_UNLOCK) {
    if (S.antiTheft) setAntiTheft(false);
    setLock(false);
  }
  else if (t == T_CMD_LED) {
    int lv = msg.toInt();
    if (lv >= 0 && lv <= 3) {
      setLedMode(lv);
      S.statusDirty = true;
#if LCD_FEEDBACK_REMOTE_LED
      displayLedFeedback();
#endif
    } else {
      Serial.printf("[LED] Bo qua gia tri khong hop le: %s\n", msg.c_str());
    }
  }
  else if (t == T_CMD_COLOR) {
    uint8_t r, g, b;
    if (parseHex6(msg.c_str(), r, g, b)) {
      setLedColor(r, g, b);
    } else {
      Serial.printf("[LED] Bo qua mau khong hop le: %s\n", msg.c_str());
    }
  }
  else if (t == T_CMD_LOCK) {
    if (msg == "1") {
      if (!S.locked) {
        setLock(true);
        S.statusDirty = true;
#if LCD_FEEDBACK_REMOTE_LOCK
        displayLockFeedback();
#endif
      } else {
        S.statusDirty = true;
      }
    }
  }
}

// Khởi tạo Wi-Fi và MQTT
void netBegin() {
  mqtt.setBufferSize(512);
  mqtt.setSocketTimeout(2);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  netClient.setTimeout(2000);
#else
  netClient.setTimeout(2);
#endif
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
#if MQTT_PORT == 8883
  configTime(0, 0, "pool.ntp.org", "time.google.com");
  netClient.setCACert(ROOT_CA);
  // netClient.setInsecure(); // Chỉ dùng khi kiểm tra lỗi TLS
#endif
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMsg);
  mqtt.setKeepAlive(60);
}

// Duy trì kết nối Wi-Fi và MQTT
void netLoop() {
  if (WiFi.status() != WL_CONNECTED) return;
#if MQTT_PORT == 8883
  if (time(nullptr) < 1700000000) return;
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
      S.statusDirty = false;
    } else {
      Serial.printf("[MQTT] failed, state=%d\n", mqtt.state());
    }
    return;
  }
  mqtt.loop();
}

// Gửi dữ liệu cảm biến và pin
void publishEnv() {
  JsonDocument d;
  d["temp"] = S.temp; d["hum"] = S.hum; d["light"] = S.light; d["batt"] = S.battPct;
  char buf[160]; serializeJson(d, buf);
  mqtt.publish(T_ENV, buf);
}

// Gửi trạng thái thiết bị
void publishStatus() {
  if (!mqtt.connected()) return;
  JsonDocument d;
  d["fan"] = S.fan; d["locked"] = S.locked; d["antitheft"] = S.antiTheft;
  d["led"] = S.ledMode; d["alarm"] = S.alarm;
  char hex[7];
  snprintf(hex, sizeof hex, "%02x%02x%02x", S.ledR, S.ledG, S.ledB);
  d["color"] = hex;
  char buf[200]; serializeJson(d, buf);
  mqtt.publish(T_STATUS, buf, true);
}

// Gửi cảnh báo MQTT
void publishAlert(const char* type) {
  if (mqtt.connected()) mqtt.publish(T_ALERT, type);
}

#endif // NETWORK_H