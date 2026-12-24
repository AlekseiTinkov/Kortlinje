#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "Buttons.h"
#include "KortlinjeDisplay.h"
class CountdownTimer {
public:
  void begin(uint8_t pin);
  bool onButton(Button b, ButtonEvent e);
  void update();
  void draw(KortlinjeDisplay& d);
  bool visible() const {
    return visible_;
  }
  bool sounding() const {
    return phase_ == Sounding;
  }
private:
  enum Phase : uint8_t { Idle,
                         Setting,
                         Running,
                         Sounding };
  Phase phase_ = Idle;
  Preferences prefs_;
  uint8_t pin_ = 10;
  uint16_t minutes_ = 1;
  uint32_t started_ = 0, soundAt_ = 0, beepAt_ = 0;
  bool visible_ = false;
  void cancel();
};
