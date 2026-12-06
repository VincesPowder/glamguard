#include <Arduino.h>
#include "config.h"
#include "state.h"
State S;
#include "sensors.h"
#include "actuators.h"
#include "display.h"
#include "buttons.h"
#include "network.h"
#include "security.h"

Btn bFan(BTN_FAN), bLed(BTN_LED), bLock(BTN_LOCK);

void setup() {
  Serial.begin(115200);
  pinMode(BTN_FAN, INPUT_PULLUP); pinMode(BTN_LED, INPUT_PULLUP);
  pinMode(BTN_LOCK, INPUT_PULLUP); pinMode(BTN_LID, INPUT_PULLUP);
  sensorsBegin(); actuatorsBegin(); displayBegin(); netBegin();
  sensorsRead();                       // có số liệu ngay từ đầu
  Serial.println("GlamGuard ready");
}

void loop() {
  static unsigned long tSensor = 0, tPub = 0;
  unsigned long now = millis();

  // --- Nút (CB4, CB7, CB8) ---
  if (readBtn(bFan) == 1) { S.fanManual = true; setFan(!S.fan); publishStatus(); }
  if (readBtn(bLed) == 1) { setLedMode(S.ledMode + 1); publishStatus(); }
  if (readBtn(bLock, LOCK_HOLD_MS) == 2) { setLock(!S.locked); publishStatus(); }

  // --- Cảm biến + quạt tự động (NC1, NC2) ---
  if (now - tSensor > 2000) {
    tSensor = now; sensorsRead();
    Serial.printf("[ENV] T=%.1f H=%.0f L=%d B=%d%%\n", S.temp, S.hum, S.light, S.battPct);
    if (!S.fanManual) {                                   // thủ công thì không ghi đè
      if (S.temp >= TEMP_ON || S.hum >= HUM_MAX) { if (!S.fan) setFan(true); }
      else if (S.temp <= TEMP_OFF && S.hum < HUM_MAX - 5) { if (S.fan) setFan(false); }
    }
  }

  securityLoop(publishAlert);
  displayLoop();
  netLoop();

  if (mqtt.connected() && now - tPub > 5000) { tPub = now; publishEnv(); publishStatus(); }
}
