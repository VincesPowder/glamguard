#ifndef CONFIG_H
#define CONFIG_H

// Cấu hình chung

// Chân GPIO
#define PIN_DHT 4 // Chân DHT
#define PIN_LDR 34 // Chân MS-CDS05
#define PIN_BATT 35 // Chân đo điện áp pin
#define PIN_SERVO 18 // Chân servo
#define PIN_BUZZER 19 // Chân buzzer
#define PIN_RELAY 23 // Chân relay
#define PIN_LED 25 // Chân LED
#define BTN_FAN 27 // Nút điều khiển quạt
#define BTN_LED 26 // Nút điều khiển LED
#define BTN_LOCK 32 // Nút khóa hộp
#define BTN_ANTI 14 // Nút bật chống trộm

// Mức logic relay 
#define RELAY_ON HIGH // Bật
#define RELAY_OFF LOW // Tắt

// Cấu hình LCD 
#define LCD_ADDR 0x27 // Địa chỉ LCD I2C
#define LCD_ENV_MS 5000UL // Thời gian hiển thị môi trường
#define LCD_BATT_MS 3000UL // Thời gian hiển thị pin
#define LCD_LOCK_MS 3000UL // Thời gian hiển thị khóa hộp & chống trộm
#define LCD_FEEDBACK_MS 3000UL // Thời gian thông báo quạt/LED
#define LCD_BLINK_MS 250UL // Chu kỳ nhấp nháy
#define LCD_RENDER_MS 100UL // Chu kỳ cập nhật LCD
#define LCD_LOWBATT_MS 3000UL // Thời gian cảnh báo pin yếu
#define LCD_LOWBATT_REPEAT_MS 15000UL // Thời gian lặp cảnh báo pin yếu
#define LCD_FEEDBACK_REMOTE_FAN 0 // Bật/tắt thông báo quạt từ web
#define LCD_FEEDBACK_REMOTE_LED 0 // Bật/tắt thông báo LED từ web
#define LCD_FEEDBACK_REMOTE_LOCK 1 // Bật/tắt thông báo khóa hộp từ web

// Ngưỡng cảm biến
#define TEMP_ON 32.0f // Ngưỡng bật quạt
#define TEMP_OFF 30.0f // Ngưỡng tắt quạt
#define HUM_MAX 80.0f // Ngưỡng độ ẩm tối đa
#define LIGHT_MAX 70 // Ngưỡng ánh sáng
#define BATT_LOW_PCT 20 // Ngưỡng pin yếu
#define BUZZER_MS 8000 // Thời gian còi hoạt động
#define LOCK_HOLD_MS 3000 // Thời gian giữ nút khóa
#define SERVO_LOCKED 90 // Góc khóa cửa
#define SERVO_OPEN 0 // Góc mở khóa

// Chế độ quạt
#define FAN_AUTO_USE_HUMIDITY 1 // Xét độ ẩm khi tự động
#define FAN_MANUAL_OVERRIDE_MS 60000UL // Thời gian ghi đè thủ công

// Cấu hình pin
#define BATT_R1 200000.0f // Điện trở R1
#define BATT_R2 100000.0f  // Điện trở R2
#define BATT_V_EMPTY  6.0f // Điện áp pin khi hết
#define BATT_V_FULL 8.4f // Điện áp pin khi đầy
#define BATT_LOW_CLEAR_PCT 25 // Ngưỡng thoát cảnh báo pin yếu

// Cấu hình led
#define T_CMD_LED  "glamguard/cmd/led"   // 0:tắt, 1:low, 2:medium, 3:high
#define T_CMD_COLOR "glamguard/cmd/color" // Màu LED, payload RRGGBB (hex)

// Cấu hình khóa hộp
#define T_CMD_LOCK "glamguard/cmd/lock"  // payload 0:mở, 1:khóa

// Lưu trạng thái vào flash (giữ khi mất điện)
#define PERSIST_NS "glamguard" // Tên vùng nhớ NVS
#define PERSIST_COLOR_DELAY_MS 5000UL // Chờ yên 5 giây mới ghi màu LED (tránh ghi flash liên tục khi kéo bánh xe màu)

// Cảm biến ánh sáng
#define LDR_HIGH_MEANS_DARK 1 // ADC cao khi tối

// Thời gian vòng lặp
#define SENSOR_MS  5000UL // Chu kỳ đọc cảm biến
#define STATUS_PUB_MS 5000UL // Chu kỳ gửi dữ liệu MQTT
#define TAMPER_DEBOUNCE_MS 50UL // Thời gian chống dội nút chống trộm

#define ANTITHEFT_BTN_REQUIRES_LOCK 1 // Chỉ bật chống trộm khi hộp đã khóa

// MQTT topic
#define T_ENV "glamguard/env" // Dữ liệu cảm biến
#define T_STATUS "glamguard/status" // Trạng thái thiết bị
#define T_CMD_FAN "glamguard/cmd/fan" // Điều khiển quạt
#define T_CMD_ANTI "glamguard/cmd/antitheft" // Chống trộm
#define T_CMD_BUZZ "glamguard/cmd/buzzer" // Buzzer
#define T_CMD_UNLOCK "glamguard/cmd/unlock" // Mở khóa hộp
#define T_ALERT "glamguard/alert" // Cảnh báo
#define T_CMD_ALL "glamguard/cmd/#" // Nhận tất cả lệnh

#endif // CONFIG_H