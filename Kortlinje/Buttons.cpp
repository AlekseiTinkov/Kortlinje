
#include "Buttons.h"

static constexpr uint8_t TOP_PIN = 11;
static constexpr uint8_t BACK_PIN = 12;

static constexpr uint32_t DEBOUNCE_MS = 30;
static constexpr uint32_t LONG_PRESS_MS = 800;

struct ButtonLevel {
  Button button;
  int adc;
  int tolerance;
};

// Верхние кнопки GPIO 11
static const ButtonLevel topLevels[] = {
  { BTN_TOP1, 0, 100 },     // zz
  { BTN_TOP2, 2630, 150 },  // brightness
  { BTN_TOP3, 2970, 150 },  // change
  { BTN_TOP4, 1930, 150 }   // bell
};

// Задние кнопки GPIO 12
static const ButtonLevel backLevels[] = {
  { BTN_BACK1, 0, 100 },     // set
  { BTN_BACK2, 1930, 150 },  // alarm
  { BTN_BACK3, 2630, 150 },  // up
  { BTN_BACK4, 2970, 150 }   // down
};

struct ButtonGroup {
  uint8_t pin;
  const ButtonLevel* levels;
  uint8_t count;

  Button raw;
  Button stable;

  uint32_t changeTime;
  uint32_t pressTime;

  bool longPressSent;
};

static ButtonGroup groups[2];

static ButtonCallback callback = nullptr;

static Button decodeButton(
  int adc,
  const ButtonGroup& group) {
  for (uint8_t i = 0; i < group.count; i++) {
    const ButtonLevel& level = group.levels[i];

    if (abs(adc - level.adc) <= level.tolerance)
      return level.button;
  }

  return BTN_NONE;
}

static void sendEvent(
  Button button,
  ButtonEvent event) {
  if (callback)
    callback(button, event);
}

static void updateGroup(ButtonGroup& group) {
  uint32_t now = millis();
  int adc = analogRead(group.pin);

  Button current = decodeButton(adc, group);

  if (current != group.raw) {
    group.raw = current;
    group.changeTime = now;
  }

  // Подавление дребезга
  if (now - group.changeTime >= DEBOUNCE_MS && group.raw != group.stable) {

    if (group.stable != BTN_NONE)
      sendEvent(group.stable, BUTTON_RELEASE);

    group.stable = group.raw;

    if (group.stable != BTN_NONE) {
      group.pressTime = now;
      group.longPressSent = false;

      sendEvent(group.stable, BUTTON_PRESS);
    }
  }

  // Длительное нажатие
  if (group.stable != BTN_NONE && !group.longPressSent && now - group.pressTime >= LONG_PRESS_MS) {

    group.longPressSent = true;

    sendEvent(group.stable, BUTTON_LONG_PRESS);
  }
}

void buttonsBegin() {
  analogReadResolution(12);

  analogSetPinAttenuation(TOP_PIN, ADC_11db);
  analogSetPinAttenuation(BACK_PIN, ADC_11db);

  groups[0] = {
    TOP_PIN,
    topLevels,
    4,
    BTN_NONE,
    BTN_NONE,
    millis(),
    0,
    false
  };

  groups[1] = {
    BACK_PIN,
    backLevels,
    4,
    BTN_NONE,
    BTN_NONE,
    millis(),
    0,
    false
  };
}

void buttonsSetCallback(ButtonCallback cb) {
  callback = cb;
}

void buttonsUpdate() {
  updateGroup(groups[0]);
  updateGroup(groups[1]);
}
