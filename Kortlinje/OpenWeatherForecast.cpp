#include "OpenWeatherForecast.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>  // Install ArduinoJson by Benoit Blanchon (v6 or v7)
#include <time.h>
#include <math.h>

namespace {
constexpr uint32_t REFRESH_MS = 30UL * 60UL * 1000UL;
constexpr uint32_t RETRY_MS = 5UL * 60UL * 1000UL;
constexpr uint16_t HTTP_TIMEOUT_MS = 3000;
struct DayForecast {
  float minTemp = 0;
  float maxTemp = 0;
  String description;
};

// Uppercase ASCII and Russian Cyrillic UTF-8 (including ё).
String upperWeatherLabel(const String& value) {
  String result;
  result.reserve(value.length());
  for (size_t i = 0; i < value.length(); ++i) {
    uint8_t c = (uint8_t)value[i];
    if (c >= 'a' && c <= 'z') {
      result += char(c - 32);
    } else if (c == 0xD0 && i + 1 < value.length()) {
      uint8_t next = (uint8_t)value[i + 1];
      result += char(0xD0);
      result += char(next >= 0xB0 && next <= 0xBF ? next - 0x20 : next);
      ++i;
    } else if (c == 0xD1 && i + 1 < value.length()) {
      uint8_t next = (uint8_t)value[i + 1];
      if (next >= 0x80 && next <= 0x8F) {
        result += char(0xD0);
        result += char(next + 0x20);
      } else if (next == 0x91) {  // ё -> Ё
        result += char(0xD0);
        result += char(0x81);
      } else {
        result += char(c);
        result += char(next);
      }
      ++i;
    } else {
      result += char(c);
    }
  }
  return result;
}
String signedTemp(int value) {
  return String(value > 0 ? "+" : "") + String(value);
}
String makeText(bool today, float minValue, float maxValue, const String& description, bool ru) {
  const String day = ru ? (today ? "СЕГОДНЯ " : "ЗАВТРА ") : (today ? "TODAY " : "TOMORROW ");
  const int minTemp = (int)roundf(minValue);
  const int maxTemp = (int)roundf(maxValue);
  String temperature = signedTemp(minTemp);
  if (minTemp != maxTemp) temperature += ".." + signedTemp(maxTemp);
  return day + upperWeatherLabel(description) + " " + temperature + "°C";
}
String encode(const String& value) {
  const char hex[] = "0123456789ABCDEF";
  String result;
  for (size_t i = 0; i < value.length(); ++i) {
    uint8_t c = (uint8_t)value[i];
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.') {
      result += (char)c;
    } else {
      result += '%';
      result += hex[c >> 4];
      result += hex[c & 15];
    }
  }
  return result;
}
}

void OpenWeatherForecast::begin(const ClockSettings& settings) {
  settings_ = &settings;
  lastAttempt_ = 0;
  attempted_ = false;
}

void OpenWeatherForecast::update() {
  if (!settings_ || settings_->apiKey.isEmpty() || settings_->city.isEmpty()) return;
  if (WiFi.status() != WL_CONNECTED) return;
  uint32_t now = millis();
  const uint32_t interval = lastFetchSucceeded_ ? REFRESH_MS : RETRY_MS;
  if (attempted_ && now - lastAttempt_ < interval) return;
  attempted_ = true;
  lastAttempt_ = now;
  const uint32_t started = millis();
  lastFetchSucceeded_ = fetch();
  Serial.printf("OpenWeather: request %s in %lu ms\n",
                lastFetchSucceeded_ ? "OK" : "FAILED",
                (unsigned long)(millis() - started));
  if (!lastFetchSucceeded_) Serial.printf("OpenWeather: %s\n", error_.c_str());
}

bool OpenWeatherForecast::fetch() {
  WiFiClientSecure client;
  client.setInsecure();  // Existing behavior: no certificate verification.
  HTTPClient http;
  const String lang = settings_->language == "EN" ? "en" : "ru";
  String url = "https://ru-api.openweathermap.org/data/2.5/forecast/daily?q=" + encode(settings_->city) + "," + encode(settings_->countryCode) + "&units=metric&lang=" + lang + "&cnt=3&appid=" + encode(settings_->apiKey);
  if (!http.begin(client, url)) {
    error_ = "HTTP begin failed";
    return false;
  }
  // Separate limits for TCP/TLS connection and response reading.
  // setTimeout() alone does not constrain connection establishment.
  http.setConnectTimeout(HTTP_TIMEOUT_MS);
  http.setTimeout(HTTP_TIMEOUT_MS);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    error_ = "HTTP " + String(code);
    if (code == 401 || code == 403) error_ += " (check API key and Daily Forecast subscription)";
    if (code == 404) error_ += " (check city/country)";
    http.end();
    return false;
  }

  JsonDocument filter;
  filter["city"]["timezone"] = true;
  filter["list"][0]["dt"] = true;
  filter["list"][0]["temp"]["min"] = true;
  filter["list"][0]["temp"]["max"] = true;
  filter["list"][0]["weather"][0]["description"] = true;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
  http.end();
  if (err) {
    error_ = String("JSON: ") + err.c_str();
    return false;
  }

  JsonArray list = doc["list"].as<JsonArray>();
  if (list.isNull() || list.size() < 3) {
    error_ = "Daily forecast contains fewer than 3 days";
    return false;
  }
  if (doc["city"]["timezone"].isNull()) {
    error_ = "Missing city timezone";
    return false;
  }

  ForecastDay parsed[3];
  for (int i = 0; i < 3; ++i) {
    JsonObject item = list[i];
    if (item["dt"].isNull() || item["temp"]["min"].isNull() || item["temp"]["max"].isNull() || item["weather"][0]["description"].isNull()) {
      error_ = "Missing daily forecast field";
      return false;
    }
    parsed[i].dt = item["dt"].as<int64_t>();
    parsed[i].minTemp = item["temp"]["min"].as<float>();
    parsed[i].maxTemp = item["temp"]["max"].as<float>();
    parsed[i].description = item["weather"][0]["description"].as<String>();
  }

  // Commit only after a fully valid response. Keep previous data on errors.
  cityTimezone_ = doc["city"]["timezone"].as<int32_t>();
  for (int i = 0; i < 3; ++i) days_[i] = parsed[i];
  dayCount_ = 3;
  error_ = "";
  Serial.printf("OpenWeather: 3 dated forecasts loaded, city timezone UTC%+ld seconds\n",
                (long)cityTimezone_);
  for (uint8_t i = 0; i < dayCount_; ++i) {
    time_t cityTime = (time_t)(days_[i].dt + (int64_t)cityTimezone_);
    struct tm date;
    gmtime_r(&cityTime, &date);  // UTC calendar functions on city-shifted timestamp
    Serial.printf("  list[%u]: dt=%lld, date=%04d-%02d-%02d %02d:%02d (city local)\n",
                  (unsigned)i, (long long)days_[i].dt,
                  date.tm_year + 1900, date.tm_mon + 1, date.tm_mday,
                  date.tm_hour, date.tm_min);
  }
  return true;
}

// Floor division, including timestamps before Unix epoch.
namespace {
int64_t dayNumber(int64_t utcSeconds, int32_t offsetSeconds) {
  int64_t seconds = utcSeconds + (int64_t)offsetSeconds;
  int64_t days = seconds / 86400;
  if (seconds < 0 && seconds % 86400 != 0) --days;
  return days;
}
}

int OpenWeatherForecast::indexForDay(int offset) const {
  if (dayCount_ == 0) return -1;
  time_t now = time(nullptr);
  // RTC/NTP has not established a valid clock yet.
  if (now < 1700000000) return -1;
  const int64_t requestedDay = dayNumber((int64_t)now, cityTimezone_) + offset;
  for (uint8_t i = 0; i < dayCount_; ++i) {
    if (dayNumber(days_[i].dt, cityTimezone_) == requestedDay) return i;
  }
  return -1;
}

bool OpenWeatherForecast::hasToday() const {
  return indexForDay(0) >= 0;
}

bool OpenWeatherForecast::hasTomorrow() const {
  return indexForDay(1) >= 0;
}

const String& OpenWeatherForecast::today() const {
  int i = indexForDay(0);
  if (i < 0) {
    todayText_ = "";
    return todayText_;
  }
  todayText_ = makeText(true, days_[i].minTemp, days_[i].maxTemp,
                        days_[i].description, settings_->language != "EN");
  return todayText_;
}

const String& OpenWeatherForecast::tomorrow() const {
  int i = indexForDay(1);
  if (i < 0) {
    tomorrowText_ = "";
    return tomorrowText_;
  }
  tomorrowText_ = makeText(false, days_[i].minTemp, days_[i].maxTemp,
                           days_[i].description, settings_->language != "EN");
  return tomorrowText_;
}

void OpenWeatherForecast::printForecastDebug(bool tomorrow) const {
  const int i = indexForDay(tomorrow ? 1 : 0);
  if (i < 0) return;
  const String& label = tomorrow ? this->tomorrow() : this->today();
  time_t cityTime = (time_t)(days_[i].dt + (int64_t)cityTimezone_);
  struct tm date;
  gmtime_r(&cityTime, &date);
  Serial.printf("%s | dt=%lld | %04d-%02d-%02d %02d:%02d (city local) | list[%d]\n",
                label.c_str(), (long long)days_[i].dt,
                date.tm_year + 1900, date.tm_mon + 1, date.tm_mday,
                date.tm_hour, date.tm_min, i);
}
