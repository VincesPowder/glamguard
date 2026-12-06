#pragma once
#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include "config.h"
#include "state.h"
LiquidCrystal_I2C lcd(0x27, 16, 2);

void displayBegin() { lcd.init(); lcd.backlight(); }

void displayLoop() {
  static unsigned long t = 0; static uint8_t page = 0;
  if (millis() - t < 2500) return;
  t = millis(); page = (page + 1) % 4;
  lcd.clear();
  char l1[17], l2[17];
  switch (page) {
    case 0: snprintf(l1,17,"Temp: %.1f C",S.temp); snprintf(l2,17,"Hum : %.0f %%",S.hum); break;
    case 1: snprintf(l1,17,"Light: %d %%",S.light); snprintf(l2,17,"Batt : %d %%",S.battPct); break;
    case 2: snprintf(l1,17,"Fan : %s",S.fan?"ON":"OFF"); snprintf(l2,17,"Lock: %s",S.locked?"LOCKED":"OPEN"); break;
    default: snprintf(l1,17,"Anti-theft:%s",S.antiTheft?"ON":"OFF"); snprintf(l2,17,"%s",S.battPct<BATT_LOW_PCT?"LOW BATTERY":"System OK");
  }
  if (S.battPct < BATT_LOW_PCT) snprintf(l2,17,"LOW BATTERY");   // NC6: ưu tiên mọi trang
  lcd.setCursor(0,0); lcd.print(l1); lcd.setCursor(0,1); lcd.print(l2);
}