// Adafruit-GFX includes this for its hardware helpers; the preview never talks to any
// hardware, so an empty stand-in is enough.
#pragma once
#include <Arduino.h>
class Adafruit_I2CDevice {
 public:
  Adafruit_I2CDevice(uint8_t = 0, void * = nullptr) {}
  bool begin(bool = true) { return false; }
  bool write(const uint8_t *, size_t, bool = true, const uint8_t * = nullptr, size_t = 0) { return false; }
  bool read(uint8_t *, size_t, bool = true) { return false; }
};
class Adafruit_SPIDevice {
 public:
  Adafruit_SPIDevice(int8_t = -1, uint32_t = 0, int = 0, int = 0, void * = nullptr) {}
  bool begin() { return false; }
  bool write(const uint8_t *, size_t, const uint8_t * = nullptr, size_t = 0) { return false; }
};
