// A stand-in for the OLED driver: keeps the same 128x64 one-bit buffer in memory and
// hands it to the preview program instead of sending it over I2C.
#pragma once
#include <Adafruit_GFX.h>

#define SSD1306_WHITE 1
#define SSD1306_BLACK 0
#define SSD1306_INVERSE 2
#define SSD1306_SWITCHCAPVCC 2
#define SSD1306_SETCONTRAST 0x81

class Adafruit_SSD1306 : public Adafruit_GFX {
 public:
  Adafruit_SSD1306(int16_t w, int16_t h, void *, int8_t = -1, uint32_t = 0, uint32_t = 0)
      : Adafruit_GFX(w, h) {}
  bool begin(uint8_t = 0, uint8_t = 0) { clearDisplay(); return true; }
  void clearDisplay() { memset(buf, 0, sizeof(buf)); }
  void display() {}
  void ssd1306_command(uint8_t) {}
  uint8_t *getBuffer() { return buf; }
  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x < 0 || y < 0 || x >= 128 || y >= 64) return;
    uint8_t &b = buf[(y / 8) * 128 + x];
    uint8_t bit = 1 << (y & 7);
    if (color == SSD1306_WHITE) b |= bit;
    else if (color == SSD1306_BLACK) b &= ~bit;
    else b ^= bit;
  }
  bool getPixelAt(int x, int y) const {
    if (x < 0 || y < 0 || x >= 128 || y >= 64) return false;
    return buf[(y / 8) * 128 + x] & (1 << (y & 7));
  }

 private:
  uint8_t buf[128 * 64 / 8] = {0};
};
