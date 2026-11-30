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
  bool     quietHours;     // silent hours: alerts flash the screen instead of beeping
  uint8_t  quietFrom;      // hour the silent hours start (0-23)
  uint8_t  quietTo;        // hour they end (0-23)
  bool     leaveAlert;     // "You forgot your bag!" when the phone walks away
  bool     peerHello;      // say hello to another clip nearby
  bool     sosEnabled;     // hold 5 s sends an SOS through the phone
  bool     busy;           // "Busy" panda with headphones: no reminders, no hellos
  uint16_t stepGoal;       // steps a day; the panda dances when you get there
  char     clipName[13];   // the name your phone and other clips see
};

struct WifiNet {
  char ssid[33];
  char pass[65];
};

extern Settings settings;

void   settingsBegin();
void   settingsSave();
// Apply "key=value;key=value". Keys: brightness, dim, sleep, scroll, art, sound, quiet,
// qfrom, qto, leave, peers, sos, busy, goal (numbers) and name (text).
// Returns false if any key or value was not accepted. Saves on success.
bool   settingsApply(const String &kv);
String settingsToString();

// Saved Wi-Fi networks (thread-safe: used from the Bluetooth, web and network tasks).
int    wifiCount();
bool   wifiGet(int index, WifiNet &out);
bool   wifiAdd(const char *ssid, const char *pass);   // updates the password if the SSID exists
bool   wifiRemove(const char *ssid);
String wifiListSsids(char sep = '\n');
uint32_t wifiListVersion();                           // bumps on every change

// Spotify may hand out a new refresh token; it is kept here.
String storedRefreshToken(const char *fromSecrets);
void   storeRefreshToken(const char *fromSecrets, const String &token);
