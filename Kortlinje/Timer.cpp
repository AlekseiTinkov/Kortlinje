#include "Timer.h"
void CountdownTimer::begin(uint8_t pin) {
  pin_ = pin;
  prefs_.begin("kort-timer", false);
  minutes_ = prefs_.getUShort("minutes", 1);
  if (minutes_ < 1 || minutes_ > 99) minutes_ = 1;
}
void CountdownTimer::cancel() {
  if (phase_ == Sounding) noTone(pin_);
  phase_ = Idle;
  visible_ = false;
  Serial.println("Timer stopped");
}
bool CountdownTimer::onButton(Button b, ButtonEvent e) {
  if (b == BTN_TOP4 && e == BUTTON_LONG_PRESS) {
    if (phase_ != Idle) {
      cancel();
      return true;
    }
    return false;
  }
  if (e != BUTTON_PRESS) return false;
  if (b == BTN_TOP4) {
    if (phase_ == Idle) {
      phase_ = Setting;
      visible_ = true;
    } else if (phase_ == Setting) {
      started_ = millis();
      phase_ = Running;
      prefs_.putUShort("minutes", minutes_);
    } else if (phase_ == Running) {
      visible_ = true;
    } else {
      cancel();
    }
    return true;
  }
  if (phase_ == Setting && (b == BTN_BACK3 || b == BTN_BACK4)) {
    if (b == BTN_BACK3 && minutes_ < 99) ++minutes_;
    if (b == BTN_BACK4 && minutes_ > 1) --minutes_;
    prefs_.putUShort("minutes", minutes_);
    return true;
  }
  return false;
}
void CountdownTimer::update() {
  const uint32_t ms = millis();
  if (phase_ == Running && ms - started_ >= (uint32_t)minutes_ * 60000UL) {
    phase_ = Sounding;
    soundAt_ = ms;
    beepAt_ = ms - 900UL;
    visible_ = true;
    Serial.println("Timer elapsed");
  }
  if (phase_ == Sounding) {
    if (ms - soundAt_ >= 60000UL) cancel();
    else if (ms - beepAt_ >= 900UL) {
      tone(pin_, 3200, 120);
      beepAt_ = ms;
    }
  }
}
void CountdownTimer::draw(KortlinjeDisplay& d) {
  if (!visible_) return;
  uint32_t remaining = (uint32_t)minutes_ * 60UL;
  if (phase_ == Running) {
    uint32_t elapsed = (millis() - started_) / 1000UL;
    remaining = elapsed >= remaining ? 0 : remaining - elapsed;
  } else if (phase_ == Sounding) remaining = 0;
  d.drawTime(remaining / 60, remaining % 60);
}
