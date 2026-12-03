// Just enough of the Arduino, FreeRTOS and Preferences APIs to compile the firmware's pure
// logic on a PC, so settings validation and the battery maths can be tested without
// hardware. Only used by tests/host/test_logic.cpp -- never by the firmware itself.
#pragma once
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <map>

// ---- String: the subset settings.cpp uses ----
class String {
 public:
  std::string s;
  String() {}
  String(const char *p) : s(p ? p : "") {}
  String(const std::string &o) : s(o) {}
  String(int v) { char b[24]; snprintf(b, sizeof(b), "%d", v); s = b; }
  String(unsigned v) { char b[24]; snprintf(b, sizeof(b), "%u", v); s = b; }
  size_t length() const { return s.size(); }
  const char *c_str() const { return s.c_str(); }
  char operator[](size_t i) const { return s[i]; }
  int indexOf(char c, int from = 0) const {
    size_t p = s.find(c, (size_t)from); return p == std::string::npos ? -1 : (int)p;
  }
  String substring(int a) const { return String(s.substr((size_t)a)); }
  String substring(int a, int b) const { return String(s.substr((size_t)a, (size_t)(b - a))); }
  long toInt() const { return strtol(s.c_str(), nullptr, 10); }
  bool operator==(const char *o) const { return s == (o ? o : ""); }
  bool operator==(const String &o) const { return s == o.s; }
  bool operator!=(const String &o) const { return s != o.s; }
  String &operator+=(const String &o) { s += o.s; return *this; }
  String &operator+=(const char *o) { s += o; return *this; }
  void reserve(size_t) {}
  bool isEmpty() const { return s.empty(); }
  void trim() {
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    s = (a == std::string::npos) ? "" : s.substr(a, b - a + 1);
  }
};
inline String operator+(const String &a, const String &b) { return String(a.s + b.s); }
inline String operator+(const String &a, const char *b) { return String(a.s + b); }
inline String operator+(const char *a, const String &b) { return String(std::string(a) + b.s); }

// ---- Arduino helpers ----
template <typename T> T _min(T a, T b) { return a < b ? a : b; }
template <typename T> T _max(T a, T b) { return a > b ? a : b; }
using std::min;
using std::max;
inline bool isDigit(char c) { return c >= '0' && c <= '9'; }
#define constrain(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))
inline bool isAlphaNumeric(char c) {
  return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

inline size_t strlcpy(char *d, const char *s, size_t n) {
  size_t l = strlen(s);
  if (n) { size_t c = l >= n ? n - 1 : l; memcpy(d, s, c); d[c] = 0; }
  return l;
}

// ---- time, pins, ADC ----
extern unsigned long g_millis;
inline unsigned long millis() { return g_millis; }
inline void delay(unsigned long ms) { g_millis += ms; }
#define INPUT 0
inline void pinMode(int, int) {}
#define ADC_11db 3
inline void analogSetPinAttenuation(int, int) {}
// The fake ADC: tests set this to the millivolts AT THE PIN (half the battery voltage).
extern int g_adc_mv;
inline uint32_t analogReadMilliVolts(int) { return (uint32_t)g_adc_mv; }

// ---- FreeRTOS mutex ----
typedef void *SemaphoreHandle_t;
#define portMAX_DELAY 0xFFFFFFFF
inline SemaphoreHandle_t xSemaphoreCreateMutex() { return (SemaphoreHandle_t)1; }
inline void xSemaphoreTake(SemaphoreHandle_t, unsigned long) {}
inline void xSemaphoreGive(SemaphoreHandle_t) {}

// ---- Preferences: an in-memory stand-in for NVS ----
class Preferences {
 public:
  std::map<std::string, long> nums;
  bool begin(const char *, bool) { return true; }
  uint8_t getUChar(const char *k, uint8_t d) { auto i = nums.find(k); return i == nums.end() ? d : (uint8_t)i->second; }
  uint16_t getUShort(const char *k, uint16_t d) { auto i = nums.find(k); return i == nums.end() ? d : (uint16_t)i->second; }
  bool getBool(const char *k, bool d) { auto i = nums.find(k); return i == nums.end() ? d : (bool)i->second; }
  void putUChar(const char *k, uint8_t v) { nums[k] = v; }
  void putUShort(const char *k, uint16_t v) { nums[k] = v; }
  void putBool(const char *k, bool v) { nums[k] = v; }
  // Strings live in their own map: the clip's name is the only one so far.
  std::map<std::string, std::string> strs;
  String getString(const char *k, const char *d) {
    auto i = strs.find(k);
    return String(i == strs.end() ? d : i->second.c_str());
  }
  void putString(const char *k, const char *v) { strs[k] = v ? v : ""; }
};
