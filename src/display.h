#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <string.h>
#include <stdio.h>
#include "config.h"
#include "state.h"

LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);

// Ký tự thanh pin
static uint8_t CHAR_FULL[8] = {31, 31, 31, 31, 31, 31, 31, 31}; // Ô đầy
static uint8_t CHAR_EMPTY[8] = {31, 0, 0, 0, 0, 0, 0, 31}; // Ô rỗng
#define CH_FULL 1
#define CH_EMPTY 2

// Các trang hiển thị
enum LcdPage : uint8_t { PAGE_ENV, PAGE_BATT, PAGE_LOCK, PAGE_LOWBATT };

// Các loại thông báo
enum LcdFeedback : uint8_t { FB_NONE, FB_FAN, FB_LED, FB_ANTI, FB_LOCK, FB_LOCKFIRST, FB_ANTI_NOOFF };

static LcdPage lcdPage = PAGE_ENV; // Trang hiện tại
static LcdPage lcdAfterWarn = PAGE_BATT; // Trang quay lại sau cảnh báo
static unsigned long lcdPageStart = 0; // Thời điểm bắt đầu trang
static unsigned long lcdLastWarnEnd = 0; // Thời điểm kết thúc cảnh báo
static unsigned long lcdLastRender = 0; // Thời điểm cập nhật LCD

static LcdFeedback lcdFb = FB_NONE; // Thông báo hiện tại
static unsigned long lcdFbBegin = 0; // Thời điểm bắt đầu gián đoạn
static unsigned long lcdFbMsgStart = 0; // Thời điểm bắt đầu thông báo

static char lcdCache[2][16]; // Lưu nội dung LCD

// Ghi một dòng, chỉ cập nhật khi nội dung thay đổi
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

// Căn giữa chuỗi
static void lcdCenter(char* out, const char* s) {
  size_t n = strlen(s);
  if (n > 16) n = 16;
  size_t pad = (16 - n) / 2;
  memset(out, ' ', 16);
  memcpy(out + pad, s, n);
  out[16] = 0;
}

// Khởi tạo LCD
void displayBegin() {
  lcd.init();
  lcd.backlight();
  lcd.createChar(CH_FULL, CHAR_FULL);
  lcd.createChar(CH_EMPTY, CHAR_EMPTY);
  lcd.clear();
  memset(lcdCache, 0, sizeof(lcdCache));
  lcdPage = PAGE_ENV;
  lcdPageStart = millis();
  lcdLastWarnEnd = millis() - LCD_LOWBATT_REPEAT_MS;
}

// Hiển thị nội dung từng trang
static void renderPage(LcdPage p) {
  char a[24], b[24];
  switch (p) {
    case PAGE_ENV:
      snprintf(a, sizeof a, "T:%.1fC H:%.0f%%", S.temp, S.hum);
      snprintf(b, sizeof b, "Light: %d%%", S.light);
      break;

    case PAGE_BATT: {
      snprintf(a, sizeof a, "Battery: %3d%%", S.battPct);
      int cells = (S.battPct * 16 + 50) / 100;
      if (S.battPct > 0 && cells == 0) 
        cells = 1;
      if (cells > 16) 
        cells = 16;
      for (int i = 0; i < 16; i++) 
        b[i] = (i < cells) ? CH_FULL : CH_EMPTY;
      b[16] = 0;
      break;
    }

    case PAGE_LOCK:
      snprintf(a, sizeof a, "Lock: %s", S.locked ? "LOCKED" : "OPEN");
      snprintf(b, sizeof b, "Anti-theft: %s", S.antiTheft ? "ON" : "OFF");
      break;

    default:
      lcdCenter(a, "LOW BATTERY");
      snprintf(b, sizeof b, "Level: %d%%", S.battPct);
      char tmp[24];
      lcdCenter(tmp, b);
      strcpy(b, tmp);
      break;
  }
  lcdRow(0, a);
  lcdRow(1, b);
}

// Hiển thị thông báo phản hồi và nhấp nháy
static void renderFeedback(unsigned long now) {
  bool visible = (((now - lcdFbMsgStart) / LCD_BLINK_MS) % 2) == 0;
  const char* s1 = "";
  const char* s2 = "";

  if (visible) {
    if (lcdFb == FB_FAN) {
      s1 = S.fan ? "FAN ON" : "FAN OFF";
    } else if (lcdFb == FB_LED) {
      s1 = (S.ledMode == 0) ? "LED OFF" : "LED ON";
      if (S.ledMode == 1) {
        s2 = "MODE: LOW";
      } else if (S.ledMode == 2) {
        s2 = "MODE: MEDIUM";
      } else if (S.ledMode == 3) {
        s2 = "MODE: HIGH";
      }
    } else if (lcdFb == FB_ANTI) {
      s1 = "ANTI-THEFT ON";
    } else if (lcdFb == FB_LOCK) {
      s1 = S.locked ? "BOX LOCKED" : "BOX UNLOCKED";
    } else if (lcdFb == FB_LOCKFIRST) {
      s1 = "LOCK BOX FIRST";
    } else if (lcdFb == FB_ANTI_NOOFF) {
      s1 = "CAN'T TURN OFF";
      s2 = "USE WEB TO OFF";
    }
  }

  char a[17], b[17];
  lcdCenter(a, s1);
  lcdCenter(b, s2);
  lcdRow(0, a);
  lcdRow(1, b);
}

// Bắt đầu hiển thị thông báo
static void lcdStartFeedback(LcdFeedback t) {
  unsigned long now = millis();
  if (lcdFb == FB_NONE) lcdFbBegin = now;
  lcdFb = t;
  lcdFbMsgStart = now;
  lcdLastRender = 0;
}

// Các hàm hiển thị phản hồi
void displayFanFeedback() { 
  lcdStartFeedback(FB_FAN); 
}

void displayLedFeedback() { 
  lcdStartFeedback(FB_LED); 
}

void displayAntiFeedback() { 
  lcdStartFeedback(FB_ANTI); 
}

void displayLockFeedback() { 
  lcdStartFeedback(FB_LOCK);
 }

void displayLockFirstFeedback() { 
  lcdStartFeedback(FB_LOCKFIRST); 
}

void displayAntiNoOffFeedback() { 
  lcdStartFeedback(FB_ANTI_NOOFF); 
}

// Lấy thời lượng từng trang
static unsigned long lcdPageDuration(LcdPage p) {
  switch (p) {
    case PAGE_ENV: 
      return LCD_ENV_MS;
    case PAGE_BATT: 
      return LCD_BATT_MS;
    case PAGE_LOCK: 
      return LCD_LOCK_MS;
    default: return LCD_LOWBATT_MS;
  }
}

// Xác định trang tiếp theo
static LcdPage lcdRegularNext(LcdPage p) {
  if (p == PAGE_ENV) {
    return PAGE_BATT;
  }
  if (p == PAGE_BATT) {
    return PAGE_LOCK;
  }
  return PAGE_ENV;
}

// Cập nhật LCD mỗi vòng lặp, không chặn chương trình
void displayLoop() {
  unsigned long now = millis();

  // Kết thúc thông báo, quay lại trang trước
  if (lcdFb != FB_NONE && (now - lcdFbMsgStart) >= LCD_FEEDBACK_MS) {
    if (lcdPage == PAGE_LOWBATT) {
      lcdPageStart = now;
    } else {
      lcdPageStart += (now - lcdFbBegin);
    }
    lcdFb = FB_NONE;
    lcdLastRender = 0;
  }

  // Chuyển trang khi không có thông báo
  if (lcdFb == FB_NONE) {
    bool timeUp = (now - lcdPageStart) >= lcdPageDuration(lcdPage);
    bool warnGone = (lcdPage == PAGE_LOWBATT) && !S.lowBatt;

    if (timeUp || warnGone) {
      if (lcdPage == PAGE_LOWBATT) {
        lcdLastWarnEnd = now;
        lcdPage = lcdAfterWarn;
      } else {
        LcdPage nxt = lcdRegularNext(lcdPage);
        if (S.lowBatt && (now - lcdLastWarnEnd) >= LCD_LOWBATT_REPEAT_MS) {
          lcdAfterWarn = nxt;
          lcdPage = PAGE_LOWBATT;
        } else {
          lcdPage = nxt;
        }
      }
      lcdPageStart = now;
      lcdLastRender = 0;
    }
  }

  // Cập nhật nội dung theo chu kỳ
  if ((now - lcdLastRender) < LCD_RENDER_MS) {
    return;
  }
  lcdLastRender = now;
  if (lcdFb != FB_NONE) {
    renderFeedback(now);
  } else {
    renderPage(lcdPage);
  }
}

#endif // DISPLAY_H;