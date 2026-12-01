#include "settings.h"
#include <Preferences.h>

Settings settings;

static Preferences prefs;
static SemaphoreHandle_t lock;

void settingsBegin() {
  lock = xSemaphoreCreateMutex();
  prefs.begin("bagclip", false);
  settings.brightness    = prefs.getUChar("bright", DEFAULT_BRIGHTNESS);
  settings.dimAfterSec   = prefs.getUShort("dim", DEFAULT_DIM_SEC);
  settings.sleepAfterMin = prefs.getUShort("sleep", DEFAULT_SLEEP_MIN);
  settings.scrollSpeed   = prefs.getUChar("scroll", DEFAULT_SCROLL);
  settings.showArt       = prefs.getBool("art", DEFAULT_SHOW_ART);
  settings.sound         = min<uint8_t>(prefs.getUChar("snd", DEFAULT_SOUND), 2);
}

void settingsSave() {
  xSemaphoreTake(lock, portMAX_DELAY);
  prefs.putUChar("bright", settings.brightness);
  prefs.putUShort("dim", settings.dimAfterSec);
  prefs.putUShort("sleep", settings.sleepAfterMin);
  prefs.putUChar("scroll", settings.scrollSpeed);
  prefs.putBool("art", settings.showArt);
  prefs.putUChar("snd", settings.sound);
  xSemaphoreGive(lock);
}

bool settingsApply(const String &kv) {
  Settings s = settings;
  bool ok = true;
  int start = 0;
  while (start < (int)kv.length()) {
    int end = kv.indexOf(';', start);
    if (end < 0) end = kv.length();
    String pair = kv.substring(start, end);
    start = end + 1;
    pair.trim();
    if (pair.isEmpty()) continue;
    int eq = pair.indexOf('=');
    if (eq < 0) { ok = false; continue; }
    String k = pair.substring(0, eq), v = pair.substring(eq + 1);
    k.trim(); v.trim();
    // Only plain whole numbers: "" or "abc" would otherwise read as 0 (e.g. sleep=0 = never).
    bool digits = v.length() > 0 && v.length() <= 5;
    for (size_t i = 0; i < v.length(); i++) if (!isDigit(v[i])) digits = false;
    if (!digits) { ok = false; continue; }
    long n = v.toInt();
    if (k == "brightness" && n >= 1 && n <= 255)      s.brightness = n;
    else if (k == "dim" && n >= 0 && n <= 3600)       s.dimAfterSec = n;
    else if (k == "sleep" && n >= 0 && n <= 240)      s.sleepAfterMin = n;
    else if (k == "scroll" && n >= 1 && n <= 5)       s.scrollSpeed = n;
    else if (k == "art" && (v == "0" || v == "1"))    s.showArt = (n == 1);
    else if (k == "sound" && n >= 0 && n <= 2)        s.sound = n;
    else ok = false;
  }
  if (ok) {
    settings = s;
    settingsSave();
  }
  return ok;
}

String settingsToString() {
  char buf[112];
  snprintf(buf, sizeof(buf), "brightness=%u;dim=%u;sleep=%u;scroll=%u;art=%d;sound=%u",
           settings.brightness, settings.dimAfterSec, settings.sleepAfterMin,
           settings.scrollSpeed, settings.showArt ? 1 : 0, settings.sound);
  return String(buf);
}
