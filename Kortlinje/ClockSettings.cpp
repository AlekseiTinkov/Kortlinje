#include "ClockSettings.h"
#include <Preferences.h>
#include <time.h>
#include <stdlib.h>

void ClockSettings::load() {
  Preferences p;
  if (!p.begin("kortlinje", true)) return;
  ssid = p.getString("ssid", "");
  password = p.getString("pass", "");
  timezone = p.getString("tz", "Europe/Moscow");
  apiKey = p.getString("owmkey", "");
  city = p.getString("city", "");
  countryCode = p.getString("country", "RU");
  language = p.getString("lang", "RU");
  p.end();
}
void ClockSettings::save() const {
  Preferences p;
  if (!p.begin("kortlinje", false)) return;
  p.putString("ssid", ssid);
  p.putString("pass", password);
  p.putString("tz", timezone);
  p.putString("owmkey", apiKey);
  p.putString("city", city);
  p.putString("country", countryCode);
  p.putString("lang", language);
  p.end();
}
const char* ClockSettings::tzRule() const {
  if (timezone == "Europe/Kaliningrad") return "EET-2";
  if (timezone == "Europe/Helsinki") return "EET-2EEST,M3.5.0/3,M10.5.0/4";
  if (timezone == "UTC") return "UTC0";
  return "MSK-3";
}
void ClockSettings::applyTimezone() const {
  setenv("TZ", tzRule(), 1);
  tzset();
}
