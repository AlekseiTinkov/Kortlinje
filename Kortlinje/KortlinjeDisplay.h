#pragma once
#include <Arduino.h>

class KortlinjeDisplay {
public:
  static constexpr uint8_t WIDTH = 42;
  static constexpr uint8_t HEIGHT = 9;

  // Auxiliary LEDs, indexed in ledMap[378..382].
  // Replace these labels after identifying the physical indicators.
  enum Indicator : uint8_t {
    INDICATOR_AM = 0,
    INDICATOR_PM = 1,
    INDICATOR_ALARM1 = 2,
    INDICATOR_ZZ = 3,
    INDICATOR_ALARM2 = 4
  };

  void begin();
  void setBrightness(uint8_t level);  // VK1640: 0..7
  void clear();
  void show();
  void setPixel(int16_t x, int16_t y, bool on = true);
  void setIndicator(Indicator indicator, bool on = true);
  void clearIndicators();
  void setAllIndicators(bool on = true);
  int16_t textWidth(const char* text);
  void drawText(int16_t x, const char* text);
  void drawTextCentered(const char* text);
  void drawTime(uint8_t hours, uint8_t minutes);
  void resetScroll();
  bool scrollText(const char* text);
  void setScrollSpeed(uint16_t interval);

private:
  static constexpr uint8_t INDICATOR_COUNT = 5;
  uint8_t indicatorState = 0;
  static constexpr uint8_t CHIP_COUNT = 3;
  static constexpr uint8_t DIN_PINS[CHIP_COUNT] = { 1, 3, 5 };
  static constexpr uint8_t CLK_PINS[CHIP_COUNT] = { 2, 4, 6 };
  uint8_t framebuffer[CHIP_COUNT][16] = {};
  int16_t scrollX = WIDTH;
  uint32_t lastScrollStep = 0;
  uint16_t scrollInterval = 75;

  void setMappedLed(uint16_t mapIndex, bool on);
  void beginTx(uint8_t chip);
  void sendByte(uint8_t chip, uint8_t data);
  void endTx(uint8_t chip);
  void command(uint8_t chip, uint8_t cmd);
};
