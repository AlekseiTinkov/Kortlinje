#pragma once
#include <Arduino.h>

struct ClockSettings {
  String ssid, password, timezone = "Europe/Moscow";
  String apiKey, city, countryCode = "RU", language = "RU";
  void load();
  void save() const;
  const char* tzRule() const;
  void applyTimezone() const;
};
