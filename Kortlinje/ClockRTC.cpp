#include "ClockRTC.h"
#include <time.h>
#include <sys/time.h>
#include <esp_sntp.h>

namespace {
constexpr uint8_t ADDRESS = 0x68;
uint8_t fromBcd(uint8_t b) {
  return (b >> 4) * 10 + (b & 15);
}
uint8_t toBcd(uint8_t n) {
  return (n / 10) * 16 + (n % 10);
}
}

bool ClockRTC::begin() {
  Wire.begin(15, 14);
  Wire.beginTransmission(ADDRESS);
  present_ = Wire.endTransmission() == 0;
  return present_;
}

bool ClockRTC::readUtc(time_t& utc) {
  if (!present_) return false;
  Wire.beginTransmission(ADDRESS);
  Wire.write(uint8_t(0x0F));
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(ADDRESS, (uint8_t)1) != 1) return false;
  const uint8_t status = Wire.read();
  if (status & 0x80) return false;  // oscillator-stop flag: time may be invalid
  Wire.beginTransmission(ADDRESS);
  Wire.write(uint8_t(0));
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(ADDRESS, (uint8_t)7) != 7) return false;
  uint8_t b[7];
  for (uint8_t& v : b) v = Wire.read();
  if (b[2] & 0x40) return false;  // require 24-hour mode
  struct tm t = {};
  t.tm_sec = fromBcd(b[0] & 0x7f);
  t.tm_min = fromBcd(b[1] & 0x7f);
  t.tm_hour = fromBcd(b[2] & 0x3f);
  t.tm_mday = fromBcd(b[4] & 0x3f);
  t.tm_mon = fromBcd(b[5] & 0x1f) - 1;
  t.tm_year = 100 + fromBcd(b[6]) + ((b[5] & 0x80) ? 100 : 0);
  if (t.tm_sec > 59 || t.tm_min > 59 || t.tm_hour > 23 || t.tm_mday < 1 || t.tm_mday > 31 || t.tm_mon < 0 || t.tm_mon > 11) return false;
  // Преобразуем tm в UTC независимо от текущего часового пояса
  char oldTZ[128] = "";
  const char* tz = getenv("TZ");
  if (tz) {
    strncpy(oldTZ, tz, sizeof(oldTZ) - 1);
    oldTZ[sizeof(oldTZ) - 1] = '\0';
  }

  setenv("TZ", "UTC0", 1);
  tzset();

  utc = mktime(&t);

  // Восстанавливаем часовой пояс
  if (tz) {
    setenv("TZ", oldTZ, 1);
  } else {
    unsetenv("TZ");
  }
  tzset();
  return utc > 1577836800;  // 2020-01-01
}

bool ClockRTC::writeUtc(time_t utc) {
  if (!present_) return false;
  struct tm t;
  if (!gmtime_r(&utc, &t)) return false;
  int year = t.tm_year + 1900;
  if (year < 2000 || year > 2199) return false;
  Wire.beginTransmission(ADDRESS);
  Wire.write(uint8_t(0));
  Wire.write(toBcd(t.tm_sec));
  Wire.write(toBcd(t.tm_min));
  Wire.write(toBcd(t.tm_hour));
  Wire.write(toBcd(t.tm_wday + 1));
  Wire.write(toBcd(t.tm_mday));
  Wire.write(toBcd(t.tm_mon + 1) | (year >= 2100 ? 0x80 : 0));
  Wire.write(toBcd(year % 100));
  if (Wire.endTransmission() != 0) return false;
  Wire.beginTransmission(ADDRESS);
  Wire.write(uint8_t(0x0F));
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(ADDRESS, (uint8_t)1) != 1) return false;
  uint8_t status = Wire.read() & ~uint8_t(0x80);
  Wire.beginTransmission(ADDRESS);
  Wire.write(uint8_t(0x0F));
  Wire.write(status);
  return Wire.endTransmission() == 0;
}

bool ClockRTC::restoreSystemTime() {
  time_t utc;
  if (!readUtc(utc)) return false;
  struct timeval tv = { utc, 0 };
  return settimeofday(&tv, nullptr) == 0;
}

bool ClockRTC::syncFromNtpIfReady() {
  if (!present_ || sntp_get_sync_status() != SNTP_SYNC_STATUS_COMPLETED) return false;
  time_t now = time(nullptr);
  return now > 1577836800 && writeUtc(now);
}
