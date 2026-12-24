#include <Arduino.h>
#include "KortlinjeDisplay.h"
#include "Buttons.h"
#include "PDMReader.h"
#include "BrightnessControl.h"
#include "ClockSettings.h"
#include "ClockWebServer.h"
#include "OpenWeatherForecast.h"
#include <WiFi.h>
#include <time.h>
#include "ClockRTC.h"
#include "Alarms.h"
#include "Timer.h"

#define BUZZER_PIN 10

// CHANGE BEFORE FLASHING: 8+ characters, unique to your device.
static constexpr char SETUP_AP_PASSWORD[] = "clockclock";
static constexpr uint8_t SETUP_BUTTON_PIN = 11;  // BTN_TOP1 ADC ladder
ClockSettings settings;
ClockWebServer webSetup(settings);
OpenWeatherForecast weather;
ClockRTC rtc;
Alarms alarms;
CountdownTimer timer;
bool rtcNtpSynced = false;
bool setupMode = false;

bool setupButtonHeld() {
  // BTN_TOP1 measured near ADC=10 in this specific project.
  // Measure repeatedly to avoid a single transient during power-on.
  analogReadResolution(12);
  uint8_t pressed = 0;
  for (int i = 0; i < 8; ++i) {
    if (analogRead(SETUP_BUTTON_PIN) < 150) ++pressed;
    delay(15);
  }
  return pressed >= 7;
}

bool ntpStarted = false;
uint32_t lastWiFiAttempt = 0;

void startClockNetwork() {
  if (settings.ssid.isEmpty()) return;
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(settings.ssid.c_str(), settings.password.c_str());
  lastWiFiAttempt = millis();
}

void updateClockNetwork() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!ntpStarted) {
      configTzTime(settings.tzRule(), "pool.ntp.org", "time.google.com");
      ntpStarted = true;
      Serial.println("Wi-Fi connected; NTP started");
    }
  } else if (!settings.ssid.isEmpty() && millis() - lastWiFiAttempt >= 15000UL) {
    lastWiFiAttempt = millis();
    WiFi.disconnect();
    WiFi.begin(settings.ssid.c_str(), settings.password.c_str());
  }
}


PDMReader pdm;
KortlinjeDisplay display;

void applyDisplayBrightness(uint8_t level) {
  display.setBrightness(level);
}
BrightnessControl brightnessControl(applyDisplayBrightness);

enum State {
  Hello,
  Clock,
  TodayWeater,
  TomorrowWeater,
  PdmTemperature,
  PdmHumidity
};

State state = State::Hello;
State lastState = (State)(state + 1);

void onButton(Button button, ButtonEvent event) {
  if (event == BUTTON_PRESS && !alarms.active() && !timer.sounding()) { tone(BUZZER_PIN, 1000, 20); }
  const char* eventName =
    event == BUTTON_PRESS ? "PRESS" : event == BUTTON_RELEASE ? "RELEASE"
                                                              : "LONG_PRESS";
  Serial.printf("Button %d: %s\n", (int)button, eventName);

  // The alarm has priority over the timer on BELL.
  if (alarms.active() || alarms.editing()) {
    alarms.onButton(button, event);
    if (!alarms.active() && !alarms.editing()) state = State::Clock;
    return;
  }
  if (timer.onButton(button, event)) {
    if (!timer.visible()) state = State::Clock;
    return;
  }
  if (timer.visible()) return;
  if (alarms.onButton(button, event)) return;

  if (button == BTN_TOP2 && event == BUTTON_PRESS) {
    const uint8_t nextMode = (brightnessControl.getMode() + 1) % 3;
    brightnessControl.setMode(nextMode);
    Serial.printf("Brightness mode: %u, level: %u, %s\n",
                  brightnessControl.getMode(),
                  brightnessControl.getLevel(),
                  brightnessControl.isDay() ? "day" : "night");
  }

  if (button == BTN_TOP3 && event == BUTTON_PRESS) {
    switch (state) {
      case State::PdmTemperature:
        state = State::PdmHumidity;
        break;
      case State::PdmHumidity:
        state = State::Clock;
        break;
      default:
        state = State::PdmTemperature;
        break;
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  settings.load();
  settings.applyTimezone();
  setupMode = setupButtonHeld();
  display.begin();
  // display.clear();
  // display.show();
  if (setupMode) {
    display.resetScroll();
    if (!webSetup.begin(SETUP_AP_PASSWORD))
      Serial.println("Could not start setup AP");
    else
      Serial.println("Setup: KORTLINJE-SETUP http://192.168.4.1");
    return;
  }
  if (rtc.begin()) {
    if (rtc.restoreSystemTime()) Serial.println("Time restored from DS3231 (UTC)");
    else Serial.println("DS3231 time unavailable; waiting for NTP");
  } else Serial.println("DS3231 not found on SDA=15 SCL=14");
  startClockNetwork();
  weather.begin(settings);
  pdm.begin();
  brightnessControl.begin();  // Display already initialized; applies stored mode

  buttonsBegin();
  buttonsSetCallback(onButton);

  alarms.begin(BUZZER_PIN);
  timer.begin(BUZZER_PIN);
  // tone(BUZZER_PIN, 4096, 500);
}

uint32_t timeoutState = 0;

void loop() {
  if (setupMode) {
    webSetup.update();
    if (display.scrollText("SETUP HTTP://192.168.4.1")) {
      display.resetScroll();
    }
    if (webSetup.restartRequested()) {
      delay(800);  // allow HTTP response to be delivered
      ESP.restart();
    }
    return;
  }
  buttonsUpdate();
  brightnessControl.update();
  pdm.update();

  alarms.update();
  timer.update();
  static bool wasAlarmOrTimer = false;
  bool alarmOrTimer = alarms.active() || alarms.editing() || timer.visible();
  if (wasAlarmOrTimer && !alarmOrTimer) state = State::Clock;
  wasAlarmOrTimer = alarmOrTimer;
  alarms.indicators(display);

  // Service network only while the regular clock screen is displayed.
  // Never start network operations during scrolling, timer or alarm UI.
  if (state == State::Clock && !timer.visible() && !alarms.active() && !alarms.editing()) {
    updateClockNetwork();
    weather.update();

    if (!rtcNtpSynced && rtc.available() && rtc.syncFromNtpIfReady()) {
      rtcNtpSynced = true;
      Serial.println("DS3231 synchronized from NTP");
    }
  }

  if (timer.visible()) {
    timer.draw(display);
    return;
  }

  if (alarms.editing()) {
    alarms.draw(display);
    return;
  }

  if (state != lastState) {
    timeoutState = millis();
    display.resetScroll();
    if (state == State::TodayWeater && weather.hasToday())
      weather.printForecastDebug(false);
    if (state == State::TomorrowWeater && weather.hasTomorrow())
      weather.printForecastDebug(true);
    lastState = state;
  }

  switch (state) {
    case State::Hello:
      display.clear();
      display.drawText(1, "Hej!♥");
      display.show();
      if (millis() - timeoutState > 3000) state = State::Clock;
      break;
    case State::Clock:
      {
        struct tm now;
        if (getLocalTime(&now, 5))
          display.drawTime(now.tm_hour, now.tm_min);
        else
          display.drawTime(0, 0);  // NTP not yet available
      }
      if (millis() - timeoutState > 5000) state = State::TodayWeater;
      break;
    case State::TodayWeater:
      if (!weather.hasToday()) {
        state = State::TomorrowWeater;
        break;
      }
      if (display.scrollText(weather.today().c_str())) state = State::TomorrowWeater;
      break;
    case State::TomorrowWeater:
      if (!weather.hasTomorrow()) {
        state = State::Clock;
        break;
      }
      if (display.scrollText(weather.tomorrow().c_str())) state = State::Clock;
      break;
    case State::PdmTemperature:
      {
        String pdmTemperature = String(pdm.temperature(), 1) + "°C ";
        display.drawTextCentered(pdmTemperature.c_str());
        if (millis() - timeoutState > 5000) state = State::PdmHumidity;
        break;
      }
    case State::PdmHumidity:
      {
        String pdmHumidity = String(pdm.humidity()) + "%";
        display.drawTextCentered(pdmHumidity.c_str());
        if (millis() - timeoutState > 5000) state = State::Clock;
        break;
      }
  }
}
