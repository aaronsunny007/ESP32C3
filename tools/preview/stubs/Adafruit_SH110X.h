// A stand-in for the 1.3" SH1106 driver, which is the default screen since 3 Dec 2026.
// Same trick as Adafruit_SSD1306.h: keep the 128x64 one-bit buffer in memory and hand it
// to the preview program instead of sending it over I2C.
#pragma once
#include <Adafruit_SSD1306.h>

#define SH110X_WHITE 1
#define SH110X_BLACK 0
#define SH110X_INVERSE 2

// ui.cpp only ever calls begin(), clearDisplay(), display(), getBuffer() and the drawing
// functions, so the SSD1306 stand-in covers it. setContrast() is the one SH110X extra.
class Adafruit_SH1106G : public Adafruit_SSD1306 {
 public:
  Adafruit_SH1106G(int16_t w, int16_t h, void *wire, int8_t rst = -1, uint32_t a = 0, uint32_t b = 0)
      : Adafruit_SSD1306(w, h, wire, rst, a, b) {}
  bool begin(uint8_t = 0, uint8_t = 0, bool = true, bool = true) { clearDisplay(); return true; }
  void setContrast(uint8_t) {}
  void oled_command(uint8_t) {}
};
