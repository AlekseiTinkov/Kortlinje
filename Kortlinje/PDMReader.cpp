#include "PDMReader.h"
#include <cstring>

PDMReader::PDMReader() = default;

void PDMReader::begin() {
  digitalWrite(PIN_EN, HIGH);  // active LOW: disabled
  pinMode(PIN_EN, OUTPUT);
  pinMode(PIN_PDM, INPUT_PULLDOWN);
  attachInterruptArg(digitalPinToInterrupt(PIN_PDM), interruptThunk, this, CHANGE);
  lastStart_ = millis() - READ_INTERVAL;  // first measurement on first update()
}

void ARDUINO_ISR_ATTR PDMReader::interruptThunk(void* arg) {
  static_cast<PDMReader*>(arg)->onEdge();
}

void ARDUINO_ISR_ATTR PDMReader::onEdge() {
  if (!capturing_) return;
  uint32_t now = micros();
  uint16_t i = count_;
  if (i < CAPACITY) {
    buffer_[i].delta = (i == 0) ? 0 : (now - lastEdge_);
    buffer_[i].level = digitalRead(PIN_PDM);
    lastEdge_ = now;
    count_ = i + 1;
  }
}

bool PDMReader::parse(uint16_t sync, uint16_t count, uint8_t payload[5]) const {
  if (sync + 80 >= count) return false;
  memset(payload, 0, 5);
  for (uint8_t bit = 0; bit < 40; ++bit) {
    uint8_t pos = bit / 8;
    payload[pos] <<= 1;
    if (buffer_[sync + 2 + bit * 2].delta > 1450) payload[pos] |= 1;
  }
  if (payload[0] != 0xA5) return false;
  return static_cast<uint8_t>(payload[0] + payload[1] + payload[2] + payload[3]) == payload[4];
}

bool PDMReader::start(uint32_t timeoutMs) {
  if (busy_) return false;
  digitalWrite(PIN_EN, HIGH);
  noInterrupts();
  count_ = 0;
  lastEdge_ = 0;
  capturing_ = true;
  interrupts();
  timeout_ = timeoutMs;
  started_ = millis();
  ready_ = false;
  busy_ = true;
  digitalWrite(PIN_EN, LOW);  // active LOW: start
  return true;
}

void PDMReader::update() {
  uint32_t now = millis();
  // Process a completed measurement before scheduling another one.
  if (!busy_ && now - lastStart_ >= READ_INTERVAL) {
    if (start()) {
      lastStart_ = now;
    }
  }

  if (!busy_) return;
  if (count_ < 164 && (uint32_t)(millis() - started_) < timeout_) return;

  noInterrupts();
  capturing_ = false;
  uint16_t count = count_;
  interrupts();
  digitalWrite(PIN_EN, HIGH);  // stop sensor
  busy_ = false;

  result_ = { Status::TOO_FEW_EDGES, NAN, 0, count };
  if (count >= 82) {
    result_.status = Status::BAD_PACKET;
    uint8_t payload[5];
    for (uint16_t i = 1; i + 80 < count; ++i) {
      if (buffer_[i].level == HIGH && buffer_[i].delta >= 3200 && buffer_[i].delta <= 4500 && parse(i, count, payload)) {
        result_ = { Status::OK,
                    static_cast<float>((payload[2] << 8) | payload[1]) / 10.0f,
                    payload[3], count };
        break;
      }
    }
  }
  if (result_.status == Status::OK) {
    temperature_ = result_.temperature;
    humidity_ = result_.humidity;
    valid_ = true;
  }
  ready_ = true;
}

PDMReader::Result PDMReader::getResult() {
  ready_ = false;
  return result_;
}
