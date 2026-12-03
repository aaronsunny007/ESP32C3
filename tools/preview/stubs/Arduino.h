// Just enough of the Arduino API to compile the clip's drawing code on a PC, so the
// screens can be checked without the hardware (tools/preview/README.md).
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <string>
#include <algorithm>
#include "Print.h"

#define PROGMEM
#define pgm_read_byte(p) (*(const uint8_t *)(p))
#define pgm_read_word(p) (*(const uint16_t *)(p))
#define pgm_read_pointer(p) (*(void *const *)(p))
#define RTC_DATA_ATTR
#define IRAM_ATTR
#define PI 3.14159265358979323846

typedef uint8_t byte;
typedef bool boolean;

template <class T> const T &_min(const T &a, const T &b) { return a < b ? a : b; }
using std::min;
using std::max;
#define constrain(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
#define abs(x) ((x) < 0 ? -(x) : (x))

inline uint32_t esp_random() { return (uint32_t)rand(); }
unsigned long millis();
inline void delay(unsigned long) {}
inline double radians(double deg) { return deg * PI / 180.0; }
class __FlashStringHelper;
#define F(x) (x)

// Enough of Arduino's String for the few places the drawing code touches it.
class String : public std::string {
 public:
  String() {}
  String(const char *s) : std::string(s ? s : "") {}
  String(const std::string &s) : std::string(s) {}
  String(int v) : std::string(std::to_string(v)) {}
  String(unsigned v) : std::string(std::to_string(v)) {}
  String(long v) : std::string(std::to_string(v)) {}
  String(unsigned long v) : std::string(std::to_string(v)) {}
  int length() const { return (int)std::string::length(); }
  const char *c_str() const { return std::string::c_str(); }
  bool isEmpty() const { return empty(); }
  void trim() {
    size_t a = find_first_not_of(" \t\r\n");
    size_t b = find_last_not_of(" \t\r\n");
    if (a == npos) { clear(); return; }
    assign(substr(a, b - a + 1));
  }
  int indexOf(char c, int from = 0) const { size_t p = find(c, from); return p == npos ? -1 : (int)p; }
  int indexOf(const char *s, int from = 0) const { size_t p = find(s, from); return p == npos ? -1 : (int)p; }
  String substring(int a) const { return String(substr(a)); }
  String substring(int a, int b) const { return String(substr(a, b - a)); }
  long toInt() const { return atol(c_str()); }
  bool startsWith(const char *s) const { return rfind(s, 0) == 0; }
  void replace(const char *a, const char *b) {
    size_t p;
    while ((p = find(a)) != npos) std::string::replace(p, strlen(a), b);
  }
  void reserve(size_t n) { std::string::reserve(n); }
};

inline bool isDigit(char c) { return c >= '0' && c <= '9'; }
inline bool isAlphaNumeric(char c) { return isalnum((unsigned char)c); }
#ifndef __GLIBC__
inline size_t strlcpy(char *dst, const char *src, size_t n) {
  size_t len = strlen(src);
  if (n) { size_t copy = len < n - 1 ? len : n - 1; memcpy(dst, src, copy); dst[copy] = 0; }
  return len;
}
#endif

struct FakeSerial {
  void begin(unsigned long) {}
  void println(const char *s = "") { fprintf(stderr, "%s\n", s); }
  void printf(const char *f, ...) { (void)f; }
};
extern FakeSerial Serial;
