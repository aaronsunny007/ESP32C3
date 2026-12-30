// Host-test stand-in for the Arduino core: just enough for ota.cpp, ble_link.h and state.h.
#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdarg>
#include <cstdlib>
#include <string>

class String {
 public:
  std::string s;
  String() {}
  String(const char *c) : s(c ? c : "") {}
  String(const std::string &x) : s(x) {}
  String(int v) : s(std::to_string(v)) {}
  String(long v) : s(std::to_string(v)) {}
  String(unsigned int v) : s(std::to_string(v)) {}
  String(unsigned long v) : s(std::to_string(v)) {}
  String(unsigned long long v) : s(std::to_string(v)) {}
  String(const String &) = default;
  String &operator=(const String &) = default;
  String &operator=(const char *c) { s = c; return *this; }
  String operator+(const String &o) const { return String(s + o.s); }
  bool operator==(const char *c) const { return s == c; }
  bool operator==(const String &o) const { return s == o.s; }
  bool operator!=(const String &o) const { return s != o.s; }
  bool startsWith(const char *p) const { return s.rfind(p, 0) == 0; }
  size_t length() const { return s.size(); }
  const char *c_str() const { return s.c_str(); }
};
inline String operator+(const char *a, const String &b) { return String(std::string(a) + b.s); }

struct SerialStub {
  void printf(const char *fmt, ...) { va_list ap; va_start(ap, fmt); vprintf(fmt, ap); va_end(ap); }
  void println(const char *s) { printf("%s\n", s); }
};
inline SerialStub Serial;

inline unsigned long test_millis = 0;
inline unsigned long millis() { return test_millis; }
inline void delay(unsigned long) {}

struct ESPStub { bool restarted = false; void restart() { restarted = true; } };
inline ESPStub ESP;
