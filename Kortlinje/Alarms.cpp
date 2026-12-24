#include "Alarms.h"
#include <time.h>

void Alarms::begin(uint8_t p) {
  pin = p;
  pinMode(pin, OUTPUT);
  prefs.begin("kort-alarms", false);
  hour[0] = prefs.getUChar("h1", 7) % 24;
  minute[0] = prefs.getUChar("m1", 0) % 60;
  hour[1] = prefs.getUChar("h2", 7) % 24;
  minute[1] = prefs.getUChar("m2", 30) % 60;
  enabled = prefs.getUChar("enabled", 0) & 3;
}
void Alarms::save() {
  prefs.putUChar("h1", hour[0]);
  prefs.putUChar("m1", minute[0]);
  prefs.putUChar("h2", hour[1]);
  prefs.putUChar("m2", minute[1]);
  prefs.putUChar("enabled", enabled);
}
void Alarms::start(uint8_t mask) {
  soundingMask = mask;
  phase = Ring;
  phaseAt = millis();
  beepAt = millis() - 600;
  Serial.printf("Alarm ringing: mask=%u, repeat=%u\n", mask, repeats);
}
void Alarms::stop() {
  noTone(pin);
  phase = Idle;
  repeats = 0;
  soundingMask = 0;
  Serial.println("Alarm stopped");
}
void Alarms::snooze() {
  noTone(pin);
  if (repeats >= 3) {
    stop();
    return;
  }
  ++repeats;
  phase = ZZ;
  phaseAt = millis();
  Serial.printf("Alarm ZZ %u/3 for 5 minutes\n", repeats);
}
bool Alarms::onButton(Button b, ButtonEvent e) {
  if (e != BUTTON_PRESS) return false;
  if (b == BTN_TOP4 && phase != Idle) {
    stop();
    return true;
  }
  if (b == BTN_TOP1 && phase == Ring) {
    snooze();
    return true;
  }
  if (b == BTN_TOP1 && phase == ZZ) return true;
  if (b == BTN_BACK1) {
    if (phase != Idle) return true;
    step = (step + 1) % 5;
    if (!step) save();
    Serial.printf("Alarm edit step: %u\n", step);
    return true;
  }
  if (b == BTN_BACK2) {
    if (phase != Idle || step) return true;
    enabled = enabled == 0 ? 1 : enabled == 1 ? 2
                               : enabled == 2 ? 3
                                              : 0;
    save();
    Serial.printf("Alarm enabled mask: %u\n", enabled);
    return true;
  }
  if ((b == BTN_BACK3 || b == BTN_BACK4) && step) {
    uint8_t i = (step - 1) / 2;
    bool editHours = (step & 1);
    uint8_t& v = editHours ? hour[i] : minute[i];
    int maxValue = editHours ? 24 : 60;
    v = (v + maxValue + (b == BTN_BACK3 ? 1 : -1)) % maxValue;
    Serial.printf("Alarm %u: %02u:%02u\n", i + 1, hour[i], minute[i]);
    return true;
  }
  return false;
}
void Alarms::update() {
  uint32_t ms = millis();
  if (phase == Ring) {
    if (ms - phaseAt >= 60000UL) snooze();
    else if (ms - beepAt >= 600UL) {
      tone(pin, 2600, 180);
      beepAt = ms;
    }
  } else if (phase == ZZ && ms - phaseAt >= 300000UL) {
    start(soundingMask);
  }
  if (phase != Idle || step) return;
  time_t now = time(nullptr);
  if (now < 1700000000) return;
  struct tm local;
  if (!localtime_r(&now, &local)) return;
  int32_t day = (local.tm_year + 1900) * 1000 + local.tm_yday;
  uint8_t mask = 0;
  for (int i = 0; i < 2; ++i) {
    if ((enabled & (1 << i)) && local.tm_hour == hour[i] && local.tm_min == minute[i] && triggeredDay[i] != day) {
      triggeredDay[i] = day;
      mask |= 1 << i;
    }
  }
  if (mask) {
    repeats = 0;
    start(mask);
  }
}
void Alarms::indicators(KortlinjeDisplay& d) {
  bool blink = ((millis() / 500) % 2) == 0;
  bool a1 = enabled & 1, a2 = enabled & 2;
  if (step == 1 || step == 2) a1 = blink;
  if (step == 3 || step == 4) a2 = blink;
  d.setIndicator(KortlinjeDisplay::INDICATOR_ALARM1, a1);
  d.setIndicator(KortlinjeDisplay::INDICATOR_ALARM2, a2);
  d.setIndicator(KortlinjeDisplay::INDICATOR_ZZ, phase == ZZ);
}
void Alarms::draw(KortlinjeDisplay& d) {
  if (!step) return;
  uint8_t i = (step - 1) / 2;
  bool blink = ((millis() / 500) % 2) == 0;
  bool editHours = step & 1;
  char str[3] = {};
  d.clear();
  if (blink || !editHours) {
    snprintf(str, sizeof(str), "%02u", hour[i]);
    char digit[2] = { str[0], 0 };
    d.drawText(1 + (str[0] == '1'), digit);
    digit[0] = str[1];
    d.drawText(10 + (str[1] == '1'), digit);
  }
  d.drawText(20, ":");
  if (blink || editHours) {
    snprintf(str, sizeof(str), "%02u", minute[i]);
    char digit[2] = { str[0], 0 };
    d.drawText(25 + (str[0] == '1'), digit);
    digit[0] = str[1];
    d.drawText(34 + (str[1] == '1'), digit);
  }
  d.show();
}
