#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include "ClockSettings.h"

class ClockWebServer {
public:
  explicit ClockWebServer(ClockSettings& settings);
  bool begin(const char* apPassword);
  void update();
  bool restartRequested() const;
private:
  ClockSettings& settings_;
  WebServer server_{ 80 };
  bool restart_ = false;
  void page();
  void save();
};
