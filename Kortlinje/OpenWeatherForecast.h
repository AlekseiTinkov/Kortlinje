#pragma once
#include <Arduino.h>
#include <time.h>
#include "ClockSettings.h"

class OpenWeatherForecast {
public:
  void begin(const ClockSettings& settings);
  void update();  // Call regularly from loop(); HTTP requests are synchronous and may still block briefly.
  bool hasData() const {
    return hasToday() || hasTomorrow();
  }
  bool hasToday() const;
  bool hasTomorrow() const;
  const String& today() const;
  const String& tomorrow() const;
  void printForecastDebug(bool tomorrow) const;
  const String& lastError() const {
    return error_;
  }

private:
  struct ForecastDay {
    int64_t dt = 0;  // Unix timestamp, UTC
    float minTemp = 0;
    float maxTemp = 0;
    String description;
  };
  const ClockSettings* settings_ = nullptr;
  ForecastDay days_[3];
  uint8_t dayCount_ = 0;
  int32_t cityTimezone_ = 0;  // Seconds east of UTC, returned by OpenWeatherMap
  mutable String todayText_, tomorrowText_;
  String error_;
  uint32_t lastAttempt_ = 0;
  bool attempted_ = false;
  bool lastFetchSucceeded_ = false;

  int indexForDay(int offset) const;
  bool fetch();
};
