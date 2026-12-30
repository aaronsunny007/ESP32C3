// Host-test stand-in for the ESP32 Update library. Writes go to a buffer the test can inspect.
#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
#define U_FLASH 0

struct UpdateStub {
  bool beginOk = true;        // what begin() returns
  bool endOk = true;          // what end() returns
  bool open = false;
  size_t declared = 0;
  std::vector<uint8_t> flash; // what has been written
  int aborts = 0;
  bool begin(size_t size, int) { if (!beginOk) return false; open = true; declared = size; flash.clear(); return true; }
  size_t write(uint8_t *d, size_t n) { if (!open) return 0; flash.insert(flash.end(), d, d + n); return n; }
  bool end(bool) { bool r = open && endOk && flash.size() == declared; open = false; return r; }
  void abort() { open = false; aborts++; }
};
inline UpdateStub Update;
