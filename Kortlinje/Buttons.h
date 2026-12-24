#pragma once
#include <Arduino.h>

enum Button {
  BTN_NONE = 0,

  BTN_TOP1,
  BTN_TOP2,
  BTN_TOP3,
  BTN_TOP4,

  BTN_BACK1,
  BTN_BACK2,
  BTN_BACK3,
  BTN_BACK4
};

enum ButtonEvent {
  BUTTON_PRESS,
  BUTTON_RELEASE,
  BUTTON_LONG_PRESS
};

typedef void (*ButtonCallback)(
  Button button,
  ButtonEvent event);

void buttonsBegin();

void buttonsUpdate();

void buttonsSetCallback(ButtonCallback callback);
