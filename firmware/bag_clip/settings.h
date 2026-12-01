// User settings and saved Wi-Fi networks, kept in flash (NVS) so they survive
// sleep, power-off and firmware updates. Changed from the phone (Bluetooth) or
// the web page (Wi-Fi).
#pragma once
#include <Arduino.h>
#include "config.h"

struct Settings {
  uint8_t  brightness;     // OLED contrast 1-255
  uint16_t dimAfterSec;    // dim the idle screen after N s (0 = never)
  uint16_t sleepAfterMin;  // deep sleep after N min with nothing playing (0 = never)
  uint8_t  scrollSpeed;    // 1-5
  bool     showArt;        // album art thumbnail
  uint8_t  sound;          // buzzer: 0 off, 1 low, 2 high
};

extern Settings settings;

void   settingsBegin();
void   settingsSave();
// Apply "key=value;key=value" (keys: brightness, dim, sleep, scroll, art, sound).
// Returns false if any key or value was not accepted. Saves on success.
bool   settingsApply(const String &kv);
String settingsToString();


