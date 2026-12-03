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
  settings.quietHours    = prefs.getBool("quiet", DEFAULT_QUIET);
  settings.quietFrom     = min<uint8_t>(prefs.getUChar("qfrom", DEFAULT_QUIET_FROM), 23);
  settings.quietTo       = min<uint8_t>(prefs.getUChar("qto", DEFAULT_QUIET_TO), 23);
  settings.leaveAlert    = prefs.getBool("leave", DEFAULT_LEAVE_ALERT);
  settings.peerHello     = prefs.getBool("peers", DEFAULT_PEER_HELLO);
  settings.sosEnabled    = prefs.getBool("sos", DEFAULT_SOS);
  settings.busy          = prefs.getBool("busy", false);
  settings.stepGoal      = prefs.getUShort("goal", DEFAULT_STEP_GOAL);
  strlcpy(settings.clipName, prefs.getString("name", DEFAULT_CLIP_NAME).c_str(), sizeof(settings.clipName));
  if (!settings.clipName[0]) strlcpy(settings.clipName, DEFAULT_CLIP_NAME, sizeof(settings.clipName));

}

void settingsSave() {
  xSemaphoreTake(lock, portMAX_DELAY);
  prefs.putUChar("bright", settings.brightness);
  prefs.putUShort("dim", settings.dimAfterSec);
  prefs.putUShort("sleep", settings.sleepAfterMin);
  prefs.putUChar("scroll", settings.scrollSpeed);
  prefs.putBool("art", settings.showArt);
  prefs.putUChar("snd", settings.sound);
  prefs.putBool("quiet", settings.quietHours);
  prefs.putUChar("qfrom", settings.quietFrom);
  prefs.putUChar("qto", settings.quietTo);
  prefs.putBool("leave", settings.leaveAlert);
  prefs.putBool("peers", settings.peerHello);
  prefs.putBool("sos", settings.sosEnabled);
  prefs.putBool("busy", settings.busy);
  prefs.putUShort("goal", settings.stepGoal);
  prefs.putString("name", settings.clipName);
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
    if (k == "name") {   // the only text setting: letters, digits, spaces, - and _
      if (v.length() == 0 || v.length() > sizeof(s.clipName) - 1) { ok = false; continue; }
      bool clean = true;
      for (size_t i = 0; i < v.length(); i++)
        if (!isAlphaNumeric(v[i]) && v[i] != ' ' && v[i] != '-' && v[i] != '_') clean = false;
      if (!clean) { ok = false; continue; }
      strlcpy(s.clipName, v.c_str(), sizeof(s.clipName));
      continue;
    }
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
    else if (k == "quiet" && (v == "0" || v == "1"))  s.quietHours = (n == 1);
    else if (k == "qfrom" && n >= 0 && n <= 23)       s.quietFrom = n;
    else if (k == "qto" && n >= 0 && n <= 23)         s.quietTo = n;
    else if (k == "leave" && (v == "0" || v == "1"))  s.leaveAlert = (n == 1);
    else if (k == "peers" && (v == "0" || v == "1"))  s.peerHello = (n == 1);
    else if (k == "sos" && (v == "0" || v == "1"))    s.sosEnabled = (n == 1);
    else if (k == "busy" && (v == "0" || v == "1"))   s.busy = (n == 1);
    else if (k == "goal" && n >= 0 && n <= 60000)     s.stepGoal = n;
    else ok = false;
  }
  if (ok) {
    settings = s;
    settingsSave();
  }
  return ok;
}

String settingsToString() {
  char buf[224];
  snprintf(buf, sizeof(buf),
           "brightness=%u;dim=%u;sleep=%u;scroll=%u;art=%d;sound=%u;quiet=%d;qfrom=%u;qto=%u;"
           "leave=%d;peers=%d;sos=%d;busy=%d;goal=%u;name=%s",
           settings.brightness, settings.dimAfterSec, settings.sleepAfterMin,
           settings.scrollSpeed, settings.showArt ? 1 : 0, settings.sound,
           settings.quietHours ? 1 : 0, settings.quietFrom, settings.quietTo,
           settings.leaveAlert ? 1 : 0, settings.peerHello ? 1 : 0, settings.sosEnabled ? 1 : 0,
           settings.busy ? 1 : 0, settings.stepGoal, settings.clipName);
  return String(buf);
}
