#pragma once
// =====================================================================
//  display.h – LCD1602 I2C (CB3, NC5, NC6) – hoạt động KHÔNG chặn (millis)
//
//  Chu kỳ thường:  Môi trường 5 s -> Pin 3 s -> Khóa/Chống trộm 3 s -> lặp lại
//  Phản hồi người dùng: bấm nút quạt/LED -> hiện ngay, nhấp nháy 3 s,
//                       rồi quay lại ĐÚNG màn hình trước đó (tiếp tục thời gian còn lại).
//  Pin yếu (NC6): chèn thêm màn hình LOW BATTERY 5 s, lặp lại sau 10 s.
// =====================================================================
#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include "config.h"
#include "state.h"

LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);

// ---- Ký tự tự tạo cho thanh pin (không dùng mã 0 vì là ký tự kết thúc chuỗi) ----
static uint8_t CHAR_FULL[8]  = {31, 31, 31, 31, 31, 31, 31, 31};  // ô đầy
static uint8_t CHAR_EMPTY[8] = {31,  0,  0,  0,  0,  0,  0, 31};  // ô rỗng (chỉ viền trên/dưới)
#define CH_FULL  1
#define CH_EMPTY 2

// ---- Các trang trong chu kỳ ----
enum LcdPage : uint8_t { PAGE_ENV, PAGE_BATT, PAGE_LOCK, PAGE_LOWBATT };
// ---- Loại thông báo phản hồi người dùng ----
enum LcdFeedback : uint8_t { FB_NONE, FB_FAN, FB_LED, FB_ANTI, FB_LOCK, FB_LOCKFIRST };

static LcdPage  lcdPage = PAGE_ENV;          // trang đang hiển thị
static LcdPage  lcdAfterWarn = PAGE_BATT;    // trang sẽ quay lại sau khi hết màn hình pin yếu
static unsigned long lcdPageStart = 0;       // lúc bắt đầu trang hiện tại
static unsigned long lcdLastWarnEnd = 0;     // lúc màn hình pin yếu kết thúc lần gần nhất
static unsigned long lcdLastRender = 0;      // lần làm mới LCD gần nhất

static LcdFeedback lcdFb = FB_NONE;          // thông báo phản hồi đang hoạt động
static unsigned long lcdFbBegin = 0;         // lúc BẮT ĐẦU gián đoạn (để bù thời gian cho trang cũ)
static unsigned long lcdFbMsgStart = 0;      // lúc thông báo MỚI NHẤT bắt đầu (tính 3 s + nhấp nháy)

static char lcdCache[2][16];                 // nội dung đã vẽ – chỉ ghi lại khi thay đổi (không nhấp nháy)

// ---------------------------------------------------------------------
//  Hàm vẽ cơ bản
// ---------------------------------------------------------------------

// Ghi 1 dòng (tự đệm khoảng trắng đủ 16 ký tự). Chỉ ghi ra LCD khi khác nội dung cũ.
static void lcdRow(uint8_t row, const char* s) {
  char buf[16];
  uint8_t i = 0;
  for (; i < 16 && s[i]; i++) buf[i] = s[i];
  for (; i < 16; i++) buf[i] = ' ';
  if (memcmp(lcdCache[row], buf, 16) == 0) return;
  memcpy(lcdCache[row], buf, 16);
  lcd.setCursor(0, row);
  for (uint8_t k = 0; k < 16; k++) lcd.write((uint8_t)buf[k]);
}

// Canh giữa chuỗi s vào out (out phải có >= 17 byte).
static void lcdCenter(char* out, const char* s) {
  size_t n = strlen(s);
  if (n > 16) n = 16;
  size_t pad = (16 - n) / 2;
  memset(out, ' ', 16);
  memcpy(out + pad, s, n);
  out[16] = 0;
}

void displayBegin() {
  lcd.init();
  lcd.backlight();
  lcd.createChar(CH_FULL, CHAR_FULL);
  lcd.createChar(CH_EMPTY, CHAR_EMPTY);
  lcd.clear();
  memset(lcdCache, 0, sizeof(lcdCache));
  lcdPage = PAGE_ENV;
  lcdPageStart = millis();
  lcdLastWarnEnd = millis() - LCD_LOWBATT_REPEAT_MS;   // cho phép cảnh báo ngay ở lần chuyển trang đầu
}

// ---------------------------------------------------------------------
//  Nội dung từng trang
// ---------------------------------------------------------------------
static void renderPage(LcdPage p) {
  char a[24], b[24];
  switch (p) {
    case PAGE_ENV:     // nhiệt độ + độ ẩm + ánh sáng trên cùng một màn hình
      snprintf(a, sizeof a, "T:%.1fC H:%.0f%%", S.temp, S.hum);
      snprintf(b, sizeof b, "Light: %d%%", S.light);
      break;

    case PAGE_BATT: {  // dòng 1: phần trăm; dòng 2: thanh pin 16 ô
      snprintf(a, sizeof a, "Battery: %3d%%", S.battPct);
      int cells = (S.battPct * 16 + 50) / 100;           // làm tròn
      if (S.battPct > 0 && cells == 0) cells = 1;        // còn pin thì luôn có ít nhất 1 ô
      if (cells > 16) cells = 16;
      for (int i = 0; i < 16; i++) b[i] = (i < cells) ? CH_FULL : CH_EMPTY;
      b[16] = 0;
      break;
    }

    case PAGE_LOCK:    // trạng thái khóa + chống trộm (cập nhật liên tục theo S)
      snprintf(a, sizeof a, "Lock: %s", S.locked ? "LOCKED" : "OPEN");
      snprintf(b, sizeof b, "Anti-theft: %s", S.antiTheft ? "ON" : "OFF");
      break;

    default:           // PAGE_LOWBATT – NC6
      lcdCenter(a, "LOW BATTERY");
      snprintf(b, sizeof b, "Level: %d%%", S.battPct);
      char tmp[24]; lcdCenter(tmp, b); strcpy(b, tmp);
      break;
  }
  lcdRow(0, a);
  lcdRow(1, b);
}

// Thông báo phản hồi: chỉ hiện nội dung của hành động, nhấp nháy theo LCD_BLINK_MS.
static void renderFeedback(unsigned long now) {
  bool visible = (((now - lcdFbMsgStart) / LCD_BLINK_MS) % 2) == 0;
  const char* s1 = "";
  const char* s2 = "";
  if (visible) {
    if (lcdFb == FB_FAN) {
      s1 = S.fan ? "FAN ON" : "FAN OFF";
    } else if (lcdFb == FB_LED) {
      s1 = (S.ledMode == 0) ? "LED OFF" : "LED ON";
      if (S.ledMode == 1) s2 = "MODE: LOW";
      else if (S.ledMode == 2) s2 = "MODE: MEDIUM";
      else if (S.ledMode == 3) s2 = "MODE: HIGH";
    } else if (lcdFb == FB_ANTI) {
      s1 = "ANTI-THEFT ON";                 // nút trên hộp chỉ bật, không tắt được
    } else if (lcdFb == FB_LOCK) {
      s1 = S.locked ? "BOX LOCKED" : "BOX UNLOCKED";   // sau khi giữ 3 s xoay khóa xong
    } else if (lcdFb == FB_LOCKFIRST) {
      s1 = "LOCK BOX FIRST";                // bấm chống trộm khi hộp chưa khóa
    }
  }
  char a[17], b[17];
  lcdCenter(a, s1);
  lcdCenter(b, s2);
  lcdRow(0, a);
  lcdRow(1, b);
}

// ---------------------------------------------------------------------
//  API cho các module khác
// ---------------------------------------------------------------------
static void lcdStartFeedback(LcdFeedback t) {
  unsigned long now = millis();
  if (lcdFb == FB_NONE) lcdFbBegin = now;   // bắt đầu gián đoạn mới; thao tác liên tiếp chỉ làm mới đồng hồ 3 s
  lcdFb = t;
  lcdFbMsgStart = now;
  lcdLastRender = 0;                         // vẽ ngay, không đợi chu kỳ làm mới
}
void displayFanFeedback() { lcdStartFeedback(FB_FAN); }   // gọi sau khi người dùng bấm nút quạt
void displayLedFeedback() { lcdStartFeedback(FB_LED); }   // gọi sau khi người dùng bấm nút LED
void displayAntiFeedback() { lcdStartFeedback(FB_ANTI); } // gọi sau khi người dùng bấm nút chống trộm
void displayLockFeedback() { lcdStartFeedback(FB_LOCK); } // gọi sau khi giữ nút khóa 3 s và servo đã xoay
void displayLockFirstFeedback() { lcdStartFeedback(FB_LOCKFIRST); } // bấm chống trộm nhưng hộp chưa khóa

// ---------------------------------------------------------------------
//  Thời lượng từng trang và trang kế tiếp trong chu kỳ thường
// ---------------------------------------------------------------------
static unsigned long lcdPageDuration(LcdPage p) {
  switch (p) {
    case PAGE_ENV:  return LCD_ENV_MS;
    case PAGE_BATT: return LCD_BATT_MS;
    case PAGE_LOCK: return LCD_LOCK_MS;
    default:        return LCD_LOWBATT_MS;
  }
}
static LcdPage lcdRegularNext(LcdPage p) {
  if (p == PAGE_ENV)  return PAGE_BATT;
  if (p == PAGE_BATT) return PAGE_LOCK;
  return PAGE_ENV;
}

// ---------------------------------------------------------------------
//  Gọi mỗi vòng lặp – không chặn
// ---------------------------------------------------------------------
void displayLoop() {
  unsigned long now = millis();

  // 1) Hết 3 s phản hồi: quay lại đúng trang cũ, bù thời gian đã tạm dừng
  //    để trang đó tiếp tục với phần thời gian còn lại.
  if (lcdFb != FB_NONE && (now - lcdFbMsgStart) >= LCD_FEEDBACK_MS) {
    if (lcdPage == PAGE_LOWBATT) {
      lcdPageStart = now;                    // bị phản hồi chen ngang: hiện lại LOW BATTERY đủ trọn thời gian
    } else {
      lcdPageStart += (now - lcdFbBegin);    // trang thường: tiếp tục với thời gian còn lại
    }
    lcdFb = FB_NONE;
    lcdLastRender = 0;
  }

  // 2) Chuyển trang (chỉ khi không có phản hồi đang hiển thị)
  if (lcdFb == FB_NONE) {
    bool timeUp   = (now - lcdPageStart) >= lcdPageDuration(lcdPage);
    bool warnGone = (lcdPage == PAGE_LOWBATT) && !S.lowBatt;   // pin phục hồi: thoát sớm
    if (timeUp || warnGone) {
      if (lcdPage == PAGE_LOWBATT) {
        lcdLastWarnEnd = now;
        lcdPage = lcdAfterWarn;                                // quay lại chu kỳ thường
      } else {
        LcdPage nxt = lcdRegularNext(lcdPage);
        if (S.lowBatt && (now - lcdLastWarnEnd) >= LCD_LOWBATT_REPEAT_MS) {
          lcdAfterWarn = nxt;                                  // chèn cảnh báo, nhớ trang kế tiếp
          lcdPage = PAGE_LOWBATT;
        } else {
          lcdPage = nxt;
        }
      }
      lcdPageStart = now;
      lcdLastRender = 0;
    }
  }

  // 3) Làm mới nội dung theo chu kỳ ngắn (số liệu và trạng thái luôn mới nhất)
  if ((now - lcdLastRender) < LCD_RENDER_MS) return;
  lcdLastRender = now;
  if (lcdFb != FB_NONE) renderFeedback(now);
  else renderPage(lcdPage);
}