#pragma once
#include <Arduino.h>
struct FakeWire {
  void begin(int = 0, int = 0) {}
  void beginTransmission(uint8_t) {}
  size_t write(uint8_t) { return 1; }
  uint8_t endTransmission(bool = true) { return 0; }
  uint8_t requestFrom(uint8_t, uint8_t) { return 0; }
  int read() { return 0; }
};
extern FakeWire Wire;
