#include "KortlinjeDisplay.h"
#include "KortlinjeFontRU.h"
#include <string.h>



// First 378 entries are 42x9, remaining 6 are auxiliary LEDs.
static const uint16_t ledMap[384] PROGMEM = {
  0x000,
  0x001,
  0x002,
  0x003,
  0x004,
  0x005,
  0x006,
  0x007,
  0x048,
  0x049,
  0x04A,
  0x04B,
  0x04C,
  0x04D,
  0x080,
  0x081,
  0x082,
  0x083,
  0x084,
  0x085,
  0x086,
  0x087,
  0x0C8,
  0x0C9,
  0x0CA,
  0x0CB,
  0x0CC,
  0x0CD,
  0x100,
  0x101,
  0x102,
  0x103,
  0x104,
  0x105,
  0x106,
  0x107,
  0x148,
  0x149,
  0x14A,
  0x14B,
  0x14C,
  0x14D,
  0x008,
  0x009,
  0x00A,
  0x00B,
  0x00C,
  0x00D,
  0x00E,
  0x00F,
  0x04E,
  0x04F,
  0x050,
  0x051,
  0x052,
  0x053,
  0x088,
  0x089,
  0x08A,
  0x08B,
  0x08C,
  0x08D,
  0x08E,
  0x08F,
  0x0CE,
  0x0CF,
  0x0D0,
  0x0D1,
  0x0D2,
  0x0D3,
  0x108,
  0x109,
  0x10A,
  0x10B,
  0x10C,
  0x10D,
  0x10E,
  0x10F,
  0x14E,
  0x14F,
  0x150,
  0x151,
  0x152,
  0x153,
  0x010,
  0x011,
  0x012,
  0x013,
  0x014,
  0x015,
  0x016,
  0x017,
  0x054,
  0x055,
  0x056,
  0x057,
  0x058,
  0x059,
  0x090,
  0x091,
  0x092,
  0x093,
  0x094,
  0x095,
  0x096,
  0x097,
  0x0D4,
  0x0D5,
  0x0D6,
  0x0D7,
  0x0D8,
  0x0D9,
  0x110,
  0x111,
  0x112,
  0x113,
  0x114,
  0x115,
  0x116,
  0x117,
  0x154,
  0x155,
  0x156,
  0x157,
  0x158,
  0x159,
  0x018,
  0x019,
  0x01A,
  0x01B,
  0x01C,
  0x01D,
  0x01E,
  0x01F,
  0x05A,
  0x05B,
  0x05C,
  0x05D,
  0x05E,
  0x05F,
  0x098,
  0x099,
  0x09A,
  0x09B,
  0x09C,
  0x09D,
  0x09E,
  0x09F,
  0x0DA,
  0x0DB,
  0x0DC,
  0x0DD,
  0x0DE,
  0x0DF,
  0x118,
  0x119,
  0x11A,
  0x11B,
  0x11C,
  0x11D,
  0x11E,
  0x11F,
  0x15A,
  0x15B,
  0x15C,
  0x15D,
  0x15E,
  0x15F,
  0x020,
  0x021,
  0x022,
  0x023,
  0x024,
  0x025,
  0x026,
  0x027,
  0x060,
  0x061,
  0x062,
  0x063,
  0x064,
  0x065,
  0x0A0,
  0x0A1,
  0x0A2,
  0x0A3,
  0x0A4,
  0x0A5,
  0x0A6,
  0x0A7,
  0x0E0,
  0x0E1,
  0x0E2,
  0x0E3,
  0x0E4,
  0x0E5,
  0x120,
  0x121,
  0x122,
  0x123,
  0x124,
  0x125,
  0x126,
  0x127,
  0x160,
  0x161,
  0x162,
  0x163,
  0x164,
  0x165,
  0x028,
  0x029,
  0x02A,
  0x02B,
  0x02C,
  0x02D,
  0x02E,
  0x02F,
  0x066,
  0x067,
  0x068,
  0x069,
  0x06A,
  0x06B,
  0x0A8,
  0x0A9,
  0x0AA,
  0x0AB,
  0x0AC,
  0x0AD,
  0x0AE,
  0x0AF,
  0x0E6,
  0x0E7,
  0x0E8,
  0x0E9,
  0x0EA,
  0x0EB,
  0x128,
  0x129,
  0x12A,
  0x12B,
  0x12C,
  0x12D,
  0x12E,
  0x12F,
  0x166,
  0x167,
  0x168,
  0x169,
  0x16A,
  0x16B,
  0x030,
  0x031,
  0x032,
  0x033,
  0x034,
  0x035,
  0x036,
  0x037,
  0x06C,
  0x06D,
  0x06E,
  0x06F,
  0x070,
  0x071,
  0x0B0,
  0x0B1,
  0x0B2,
  0x0B3,
  0x0B4,
  0x0B5,
  0x0B6,
  0x0B7,
  0x0EC,
  0x0ED,
  0x0EE,
  0x0EF,
  0x0F0,
  0x0F1,
  0x130,
  0x131,
  0x132,
  0x133,
  0x134,
  0x135,
  0x136,
  0x137,
  0x16C,
  0x16D,
  0x16E,
  0x16F,
  0x170,
  0x171,
  0x038,
  0x039,
  0x03A,
  0x03B,
  0x03C,
  0x03D,
  0x03E,
  0x03F,
  0x072,
  0x073,
  0x074,
  0x075,
  0x076,
  0x077,
  0x0B8,
  0x0B9,
  0x0BA,
  0x0BB,
  0x0BC,
  0x0BD,
  0x0BE,
  0x0BF,
  0x0F2,
  0x0F3,
  0x0F4,
  0x0F5,
  0x0F6,
  0x0F7,
  0x138,
  0x139,
  0x13A,
  0x13B,
  0x13C,
  0x13D,
  0x13E,
  0x13F,
  0x172,
  0x173,
  0x174,
  0x175,
  0x176,
  0x177,
  0x040,
  0x041,
  0x042,
  0x043,
  0x044,
  0x045,
  0x046,
  0x047,
  0x078,
  0x079,
  0x07A,
  0x07B,
  0x07C,
  0x07D,
  0x0C0,
  0x0C1,
  0x0C2,
  0x0C3,
  0x0C4,
  0x0C5,
  0x0C6,
  0x0C7,
  0x0F8,
  0x0F9,
  0x0FA,
  0x0FB,
  0x0FC,
  0x0FD,
  0x140,
  0x141,
  0x142,
  0x143,
  0x144,
  0x145,
  0x146,
  0x147,
  0x178,
  0x179,
  0x17A,
  0x17B,
  0x17C,
  0x17D,
  0x07E,
  0x07F,
  0x0FE,
  0x17E,
  0x0FF,
  0x17F,
};



void KortlinjeDisplay::beginTx(uint8_t chip) {
  digitalWrite(CLK_PINS[chip], HIGH);
  digitalWrite(DIN_PINS[chip], HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_PINS[chip], LOW);
  delayMicroseconds(3);
  digitalWrite(CLK_PINS[chip], LOW);
}

void KortlinjeDisplay::sendByte(uint8_t chip, uint8_t data) {
  for (uint8_t i = 0; i < 8; ++i) {
    digitalWrite(CLK_PINS[chip], LOW);
    digitalWrite(DIN_PINS[chip], (data & 1) ? HIGH : LOW);
    delayMicroseconds(3);
    digitalWrite(CLK_PINS[chip], HIGH);
    delayMicroseconds(3);
    data >>= 1;
  }
  digitalWrite(CLK_PINS[chip], LOW);
}

void KortlinjeDisplay::endTx(uint8_t chip) {
  digitalWrite(CLK_PINS[chip], LOW);
  digitalWrite(DIN_PINS[chip], LOW);
  delayMicroseconds(3);
  digitalWrite(CLK_PINS[chip], HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_PINS[chip], HIGH);
  delayMicroseconds(3);
}

void KortlinjeDisplay::command(uint8_t chip, uint8_t cmd) {
  beginTx(chip);
  sendByte(chip, cmd);
  endTx(chip);
}

void KortlinjeDisplay::begin() {
  for (uint8_t c = 0; c < CHIP_COUNT; ++c) {
    pinMode(DIN_PINS[c], OUTPUT);
    pinMode(CLK_PINS[c], OUTPUT);
    digitalWrite(DIN_PINS[c], HIGH);
    digitalWrite(CLK_PINS[c], HIGH);
  }
  delay(100);
  for (uint8_t c = 0; c < CHIP_COUNT; ++c) {
    command(c, 0x40);
    command(c, 0x8F);
  }
}

void KortlinjeDisplay::setBrightness(uint8_t level) {
  if (level > 7) level = 7;
  for (uint8_t c = 0; c < CHIP_COUNT; ++c) command(c, 0x88 | level);
}

void KortlinjeDisplay::clear() {
  memset(framebuffer, 0, sizeof(framebuffer));
}

void KortlinjeDisplay::setMappedLed(uint16_t mapIndex, bool on) {
  if (mapIndex >= 384) return;
  uint16_t raw = pgm_read_word(&ledMap[mapIndex]);
  uint8_t chip = raw >> 7;
  if (chip >= CHIP_COUNT) return;
  uint8_t addr = (raw & 127) >> 3;
  uint8_t mask = 1U << (raw & 7);
  if (on) framebuffer[chip][addr] |= mask;
  else framebuffer[chip][addr] &= ~mask;
}

void KortlinjeDisplay::setPixel(int16_t x, int16_t y, bool on) {
  if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
  setMappedLed((uint16_t)y * WIDTH + x, on);
}

void KortlinjeDisplay::setIndicator(Indicator indicator, bool on) {
  const uint8_t index = static_cast<uint8_t>(indicator);
  if (index >= INDICATOR_COUNT) return;
  if (on) indicatorState |= (uint8_t)(1U << index);
  else indicatorState &= (uint8_t) ~(1U << index);
}

void KortlinjeDisplay::clearIndicators() {
  indicatorState = 0;
}

void KortlinjeDisplay::setAllIndicators(bool on) {
  indicatorState = on ? (uint8_t)((1U << INDICATOR_COUNT) - 1U) : 0;
}

void KortlinjeDisplay::show() {
  // Restore the five physical indicators after any framebuffer clear.
  for (uint8_t i = 0; i < INDICATOR_COUNT; ++i)
    setMappedLed(WIDTH * HEIGHT + i, (indicatorState & (1U << i)) != 0);

  for (uint8_t c = 0; c < CHIP_COUNT; ++c) {
    command(c, 0x40);
    beginTx(c);
    sendByte(c, 0xC0);
    for (uint8_t a = 0; a < 16; ++a) sendByte(c, framebuffer[c][a]);
    endTx(c);
  }
}

static uint32_t nextCodepoint(const char*& p) {
  uint8_t a = (uint8_t)*p++;
  if (a < 0x80) return a;
  if ((a & 0xE0) == 0xC0 && *p) {
    uint8_t b = (uint8_t)*p++;
    return ((uint32_t)(a & 0x1F) << 6) | (b & 0x3F);
  }
  if ((a & 0xF0) == 0xE0 && p[0] && p[1]) {
    uint8_t b = (uint8_t)*p++, c = (uint8_t)*p++;
    return ((uint32_t)(a & 0x0F) << 12) | ((uint32_t)(b & 0x3F) << 6) | (c & 0x3F);
  }
  if ((a & 0xF8) == 0xF0 && p[0] && p[1] && p[2]) {
    uint8_t b = (uint8_t)*p++, c = (uint8_t)*p++, d = (uint8_t)*p++;
    return ((uint32_t)(a & 7) << 18) | ((uint32_t)(b & 63) << 12)
           | ((uint32_t)(c & 63) << 6) | (d & 63);
  }
  return '?';
}

int16_t KortlinjeDisplay::textWidth(const char* text) {
  int16_t total = 0;
  while (*text) {
    uint32_t cp = nextCodepoint(text);
    const uint8_t* glyph = KortlinjeFontRU::findGlyph(cp);
    if (!glyph) glyph = KortlinjeFontRU::findGlyph(' ');
    total += KortlinjeFontRU::glyphWidth(glyph) + 1;
  }
  return total ? total - 1 : 0;
}

void KortlinjeDisplay::drawText(int16_t x, const char* text) {
  while (*text && x < WIDTH) {
    uint32_t cp = nextCodepoint(text);
    const uint8_t* glyph = KortlinjeFontRU::findGlyph(cp);
    if (!glyph) glyph = KortlinjeFontRU::findGlyph(' ');
    uint8_t w = KortlinjeFontRU::glyphWidth(glyph);
    if (x + w > 0) {
      for (uint8_t y = 0; y < HEIGHT; ++y)
        for (uint8_t col = 0; col < w; ++col)
          if (KortlinjeFontRU::glyphPixel(glyph, col, y))
            setPixel(x + col, y);
    }
    x += w + 1;
  }
}

void KortlinjeDisplay::drawTextCentered(const char* text) {
  if (!text) return;

  int16_t x = (WIDTH - textWidth(text)) / 2;

  clear();
  drawText(x, text);
  show();
}

void KortlinjeDisplay::drawTime(uint8_t hours, uint8_t minutes) {
  char digit[2] = { 0, 0 };
  clear();
  auto drawDigit = [&](int x, uint8_t value) {
    digit[0] = '0' + value;
    if (value == 1) x++;
    drawText(x, digit);
  };
  drawDigit(1, hours / 10);
  drawDigit(10, hours % 10);
  drawText(20, ":");
  drawDigit(25, minutes / 10);
  drawDigit(34, minutes % 10);
  show();
}

void KortlinjeDisplay::resetScroll() {
  scrollX = WIDTH;
  lastScrollStep = 0;
}

void KortlinjeDisplay::setScrollSpeed(uint16_t interval) {
  scrollInterval = interval ? interval : 1;
}

bool KortlinjeDisplay::scrollText(const char* text) {
  if (!text) return true;
  if (scrollX < -textWidth(text)) return true;

  uint32_t now = millis();
  if (now - lastScrollStep < scrollInterval) return false;
  lastScrollStep = now;

  clear();
  drawText(scrollX, text);
  show();
  --scrollX;
  return scrollX < -textWidth(text);
}
