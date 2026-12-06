#pragma once
// ---- Chân ----
#define PIN_DHT 4
#define PIN_LDR 34
#define PIN_BATT 35
#define PIN_SERVO 18
#define PIN_BUZZER 19
#define PIN_RELAY 23 //ledFan
#define PIN_LED 25 //ledMirror
#define BTN_FAN 27
#define BTN_LED 26
#define BTN_LOCK 32
#define BTN_LID 33

// ---- Ngưỡng ----
#define TEMP_ON 32.0f
#define TEMP_OFF 30.0f          // hysteresis, tránh quạt bật tắt liên tục
#define HUM_MAX 80.0f
#define LIGHT_MAX 70
#define BATT_LOW_PCT 20
#define BUZZER_MS 8000          // NC4: tắt sau 5-10 s
#define LOCK_HOLD_MS 3000       // CB8: giữ nút 3 s
#define SERVO_LOCKED 90
#define SERVO_OPEN 0

// ---- MQTT topic ----
#define T_ENV "glamguard/env"
#define T_STATUS "glamguard/status"
#define T_CMD_FAN "glamguard/cmd/fan"
#define T_CMD_ANTI "glamguard/cmd/antitheft"
#define T_CMD_BUZZ "glamguard/cmd/buzzer"
#define T_CMD_UNLOCK "glamguard/cmd/unlock"   // nút "MỞ HỘP" trên web
#define T_ALERT "glamguard/alert"
#define T_CMD_ALL "glamguard/cmd/#"