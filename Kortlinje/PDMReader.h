#pragma once
#include <Arduino.h>

class PDMReader {
public:
  enum class Status : uint8_t { OK,
                                TOO_FEW_EDGES,
                                BAD_PACKET };
  struct Result {
    Status status;
    float temperature;
    uint8_t humidity;
    uint16_t edges;
  };

  PDMReader();
  void begin();
  bool start(uint32_t timeoutMs = 650);
  void update();
  bool isBusy() const {
    return busy_;
  }
  bool available() const {
    return ready_;
  }
  Result getResult();  // clears available flag
  bool hasData() const {
    return valid_;
  }
  float temperature() const {
    return temperature_;
  }
  uint8_t humidity() const {
    return humidity_;
  }

private:
  static constexpr uint8_t PIN_PDM = 9;
  static constexpr uint8_t PIN_EN = 8;
  static constexpr uint16_t CAPACITY = 200;
  struct Edge {
    uint32_t delta;
    uint8_t level;
  };
  volatile Edge buffer_[CAPACITY] = {};
  volatile uint16_t count_ = 0;
  volatile uint32_t lastEdge_ = 0;
  volatile bool capturing_ = false;
  bool busy_ = false;
  bool ready_ = false;
  uint32_t started_ = 0;
  uint32_t timeout_ = 650;
  Result result_ = { Status::TOO_FEW_EDGES, NAN, 0, 0 };
  static void ARDUINO_ISR_ATTR interruptThunk(void* arg);
  void ARDUINO_ISR_ATTR onEdge();
  bool parse(uint16_t sync, uint16_t count, uint8_t payload[5]) const;
  static constexpr uint32_t READ_INTERVAL = 60000;
  uint32_t lastStart_ = 0;
  bool valid_ = false;
  float temperature_ = NAN;
  uint8_t humidity_ = 0;
};
