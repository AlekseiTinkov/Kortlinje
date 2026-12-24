#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "Buttons.h"
#include "KortlinjeDisplay.h"
class Alarms {
public:
  void begin(uint8_t pin);
  bool onButton(Button b, ButtonEvent e);
  void update();
  bool editing() const {
    return step != 0;
  }
  bool ringing() const {
    return phase == Ring;
  }
  bool active() const {
    return phase != Idle;
  }
  void draw(KortlinjeDisplay& d);
  void indicators(KortlinjeDisplay& d);
private:
  enum Phase { Idle,
               Ring,
               ZZ };
  Phase phase = Idle;
  uint8_t hour[2] = { 7, 7 }, minute[2] = { 0, 30 };
  uint8_t enabled = 0, step = 0, repeats = 0, pin = 10;
  uint8_t soundingMask = 0;
  int32_t triggeredDay[2] = { -1, -1 };
  uint32_t phaseAt = 0, beepAt = 0;
  Preferences prefs;
  void save();
  void start(uint8_t mask);
  void snooze();
  void stop();
};
