#pragma once
#include <Arduino.h>
#include <Wire.h>

class ClockRTC {
public:
  bool begin();  // SDA=15, SCL=14
  bool available() const {
    return present_;
  }
  bool restoreSystemTime();   // DS3231 UTC -> ESP32 system clock
  bool syncFromNtpIfReady();  // once SNTP has actually synchronized
private:
  bool present_ = false;
  bool readUtc(time_t& utc);
  bool writeUtc(time_t utc);
};
