#pragma once
#include <Arduino.h>
#include <Preferences.h>

class BrightnessControl {
public:
  static constexpr uint8_t PIN_CDS = 7;
  static constexpr uint8_t DAY_LEVELS[3] = { 3, 5, 7 };
  static constexpr uint8_t NIGHT_LEVELS[3] = { 0, 1, 2 };
  using ApplyFn = void (*)(uint8_t level);

  explicit BrightnessControl(ApplyFn apply);
  void begin();
  void update();               // Poll CdS only, never buttons
  void setMode(uint8_t mode);  // 0, 1, 2
  uint8_t getMode() const {
    return mode_;
  }
  uint8_t getLevel() const {
    return level_;
  }
  bool isDay() const {
    return day_;
  }
private:
  static constexpr uint32_t CDS_STABLE_MS = 1500;
  ApplyFn apply_;
  Preferences prefs_;
  uint8_t mode_ = 1;
  uint8_t level_ = 255;
  bool day_ = true;
  bool pendingDay_ = true;
  uint32_t changedAt_ = 0;
  void applyLevel();
};
