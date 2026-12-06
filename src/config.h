#pragma once
// =====================================================================
//  config.h – Cấu hình chung: chân GPIO, ngưỡng, thời gian, MQTT topic
//  Giữ NGUYÊN toàn bộ GPIO, ngưỡng và topic cũ; chỉ bổ sung hằng số mới.
// =====================================================================

// ---- Chân GPIO (GIỮ NGUYÊN) ----
#define PIN_DHT    4     // DHT11 (thật) / DHT22 (Wokwi)
#define PIN_LDR    34    // MS-CDS05 (chỉ đọc, ADC1)
#define PIN_BATT   35    // đo pin qua cầu chia áp (chỉ đọc, ADC1)
#define PIN_SERVO  18    // servo SG90 – khóa hộp (CB8)
#define PIN_BUZZER 19    // còi báo động (NC4)
#define PIN_RELAY  23    // relay cấp nguồn quạt (CB4, NC2)
#define PIN_LED    25    // dải LED quanh gương (CB7) – PWM
#define BTN_FAN    27    // nút quạt (CB4)
#define BTN_LED    26    // nút LED (CB7)
#define BTN_LOCK   32    // nút khóa/mở khóa – giữ 3 s (CB8); đồng thời là nút phát hiện
                         // chống trộm (NC3): khi chống trộm BẬT, chỉ cần có nhấn là báo động
#define BTN_ANTI   14    // nút BẬT chế độ chống trộm trên hộp (chỉ bật, không tắt được;
                         // muốn tắt phải dùng web). Chân mới, trước đây chưa dùng.
// (Đã bỏ BTN_LID – GPIO33: hộp chỉ có 4 nút: quạt, LED, khóa/phát hiện trộm, bật chống trộm)

// ---- Mức logic của relay (GIỮ NGUYÊN theo code cũ: relay kích mức THẤP) ----
// Nếu module relay thật kích mức CAO thì chỉ cần đổi 2 dòng này.
#define RELAY_ON   LOW
#define RELAY_OFF  HIGH

// ---- Màn hình LCD1602 I2C (CB3) ----
#define LCD_ADDR              0x27     // địa chỉ I2C của LCD (một số module dùng 0x3F)
#define LCD_ENV_MS            5000UL   // màn hình môi trường: 5 giây
#define LCD_BATT_MS           3000UL   // màn hình pin: 3 giây
#define LCD_LOCK_MS           3000UL   // màn hình khóa + chống trộm: 3 giây
#define LCD_FEEDBACK_MS       3000UL   // thông báo quạt/LED nhấp nháy 3 giây
#define LCD_BLINK_MS          250UL    // chu kỳ nhấp nháy (hiện 250 ms / tắt 250 ms) – số nhỏ hơn = nháy nhanh hơn
#define LCD_RENDER_MS         100UL    // tần suất làm mới nội dung LCD
#define LCD_LOWBATT_MS        3000UL   // NC6: màn hình cảnh báo pin yếu hiện 3 giây
#define LCD_LOWBATT_REPEAT_MS 15000UL  // NC6: cảnh báo lại sau khi lần trước kết thúc 15 giây
// 1 = lệnh quạt từ web cũng bật thông báo FAN ON/OFF trên LCD, 0 = chỉ khi bấm nút vật lý
#define LCD_FEEDBACK_REMOTE_FAN 0

// ---- Ngưỡng (GIỮ NGUYÊN) ----
#define TEMP_ON      32.0f   // bật quạt tự động khi nhiệt độ >= ngưỡng này
#define TEMP_OFF     30.0f   // tắt quạt khi <= ngưỡng này (hysteresis, tránh bật tắt liên tục)
#define HUM_MAX      80.0f   // độ ẩm tối đa
#define LIGHT_MAX    70      // (ngưỡng ánh sáng – hiện do Node-RED xử lý cảnh báo W8)
#define BATT_LOW_PCT 20      // NC6: dưới mức này hiển thị LOW BATTERY
#define BUZZER_MS    8000    // NC4: còi tự tắt sau 8 s (trong khoảng 5-10 s)
#define LOCK_HOLD_MS 3000    // CB8: giữ nút khóa 3 s
#define SERVO_LOCKED 90
#define SERVO_OPEN   0

// ---- Quạt tự động (NC2) và ghi đè thủ công (CB4) ----
// 1 = tự động còn xét cả độ ẩm (giữ hành vi code cũ); 0 = chỉ xét nhiệt độ đúng đặc tả NC2
#define FAN_AUTO_USE_HUMIDITY 1
// Thủ công ghi đè tự động trong 1 phút, sau đó chế độ tự động hoạt động lại
#define FAN_MANUAL_OVERRIDE_MS 60000UL

// ---- Pin (NC5): 2 pin 18650 nối tiếp + cầu chia áp 100k/47k ----
#define BATT_R1            100000.0f  // điện trở nối với cực dương pin
#define BATT_R2            47000.0f   // điện trở nối với GND (đầu ra vào ADC)
#define BATT_V_EMPTY       6.0f       // 2S: 3.0 V x 2 = hết pin
#define BATT_V_FULL        8.4f       // 2S: 4.2 V x 2 = đầy pin
// Trễ khi thoát trạng thái pin yếu (tránh nhấp nháy cảnh báo khi điện áp dao động).
// Đặt bằng BATT_LOW_PCT nếu muốn tắt trễ.
#define BATT_LOW_CLEAR_PCT 25

// ---- Cảm biến ánh sáng ----
// 1 = ADC càng cao càng tối (giữ cách đổi của code cũ); 0 = ADC càng cao càng sáng
#define LDR_HIGH_MEANS_DARK 1

// ---- Thời gian vòng lặp ----
#define SENSOR_MS       2000UL   // chu kỳ đọc cảm biến (NC1)
#define STATUS_PUB_MS   5000UL   // chu kỳ gửi env + status lên MQTT
#define TAMPER_DEBOUNCE_MS 50UL  // chống rung nút khóa khi dùng để phát hiện trộm (NC3)

// 1 = chỉ bật được chống trộm khi hộp ĐÃ KHÓA (áp dụng cho cả nút trên hộp lẫn lệnh bật từ web);
// 0 = bật lúc nào cũng được. Lệnh TẮT từ web luôn được phép.
#define ANTITHEFT_BTN_REQUIRES_LOCK 1

// ---- MQTT topic (GIỮ NGUYÊN) ----
#define T_ENV        "glamguard/env"
#define T_STATUS     "glamguard/status"
#define T_CMD_FAN    "glamguard/cmd/fan"
#define T_CMD_ANTI   "glamguard/cmd/antitheft"
#define T_CMD_BUZZ   "glamguard/cmd/buzzer"
#define T_CMD_UNLOCK "glamguard/cmd/unlock"   // nút "Mở HỘP" trên web
#define T_ALERT      "glamguard/alert"
#define T_CMD_ALL "glamguard/cmd/#"
