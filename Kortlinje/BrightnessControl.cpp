#include "BrightnessControl.h"

BrightnessControl::BrightnessControl(ApplyFn apply)
  : apply_(apply) {}

void BrightnessControl::begin() {
  pinMode(PIN_CDS, INPUT);
  prefs_.begin("kort-bright", false);
  mode_ = prefs_.getUChar("mode", 1);
  if (mode_ > 2) mode_ = 1;
  day_ = (digitalRead(PIN_CDS) == HIGH);
  pendingDay_ = day_;
  changedAt_ = millis();
  applyLevel();
}

void BrightnessControl::setMode(uint8_t mode) {
  if (mode > 2 || mode == mode_) return;
  mode_ = mode;
  prefs_.putUChar("mode", mode_);
  applyLevel();
}

void BrightnessControl::update() {
  const bool current = digitalRead(PIN_CDS) == HIGH;
  const uint32_t now = millis();
  if (current != pendingDay_) {
    pendingDay_ = current;
    changedAt_ = now;
  }
  if (pendingDay_ != day_ && (uint32_t)(now - changedAt_) >= CDS_STABLE_MS) {
    day_ = pendingDay_;
    applyLevel();
  }
}

void BrightnessControl::applyLevel() {
  const uint8_t next = day_ ? DAY_LEVELS[mode_] : NIGHT_LEVELS[mode_];
  if (next == level_) return;
  level_ = next;
  if (apply_) apply_(level_);
}
