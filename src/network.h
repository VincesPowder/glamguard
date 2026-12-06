#pragma once
// =====================================================================
//  network.h – Wi-Fi + MQTT (NC1, W2-W7): gửi số liệu/trạng thái, nhận lệnh
//  Cấu trúc JSON và tên topic GIỮ NGUYÊN để không ảnh hưởng Node-RED/website.
// =====================================================================
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "secrets.h"          // WIFI_SSID, WIFI_PASS, MQTT_HOST, MQTT_PORT (xem secrets.example.h)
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

void publishStatus();   // khai báo trước vì onMsg dùng

// Nhận lệnh từ web (qua Node-RED -> MQTT)
void onMsg(char* topic, byte* p, unsigned int len) {
  String msg;
  msg.reserve(len);
  for (unsigned int i = 0; i < len; i++) msg += (char)p[i];
  msg.trim();
  msg.toUpperCase();                      // chấp nhận "on", "ON", " On "...
  String t = topic;

  if (t == T_CMD_FAN) {                   // W5: bật/tắt quạt từ xa (thủ công ghi đè tự động)
    fanManualSet(msg == "ON");
#if LCD_FEEDBACK_REMOTE_FAN
    displayFanFeedback();
#endif
  }
  else if (t == T_CMD_ANTI) {             // W6: bật/tắt chế độ chống trộm
    bool wantOn = (msg == "ON");          // web được phép cả bật lẫn tắt
#if ANTITHEFT_BTN_REQUIRES_LOCK
    if (wantOn && !S.locked) {            // chỉ bật được khi hộp đã khóa
      Serial.println("[ANTI] Tu choi lenh web: hop chua khoa");
      S.statusDirty = true;               // gửi lại trạng thái thật để web cập nhật đúng
    } else
#endif
    setAntiTheft(wantOn);
  }
  else if (t == T_CMD_BUZZ) {             // W7: dừng còi
    if (S.alarm) alarmOff();
  }
  else if (t == T_CMD_UNLOCK) {           // nút "Mở HỘP" trên web (không thuộc W1-W8, giữ nguyên code cũ)
    if (S.antiTheft) setAntiTheft(false); // mở khóa từ xa thì tự tắt chống trộm, tránh trạng thái "bật nhưng đã mở"
    setLock(false);
  }
}

void netBegin() {
  mqtt.setBufferSize(512);
  mqtt.setSocketTimeout(2);               // giây – tránh treo vòng lặp khi broker không phản hồi
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  wifi.setTimeout(2000);                  // core 3.x: đơn vị mili giây
#else
  netClient.setTimeout(2);                   // core 2.x: đơn vị giây
#endif
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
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

// NC1/W3/W2: số liệu môi trường + pin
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
