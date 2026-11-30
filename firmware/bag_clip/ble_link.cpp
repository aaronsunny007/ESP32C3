#include "ble_link.h"
#include <NimBLEDevice.h>
#include "config.h"
#include "settings.h"
#include "battery.h"
#include "pet.h"
#include "reminders.h"
#include "habits.h"
#include "cards.h"
#include "notes.h"
#include "steps.h"
#include "sound.h"
#include <time.h>

static NimBLECharacteristic *statusChar = nullptr;
static NimBLECharacteristic *buttonsChar = nullptr;
static NimBLECharacteristic *eventChar = nullptr;
static volatile bool eventListening = false;

// Lists (reminders, habits, cards, notes) arrive on the Bluetooth task, but the screen
// reads them on the main loop's task. Rather than lock every list, a write is parked here
// and applied by bleProcessData() from loop(), so a list is never half-rewritten while a
// screen is drawing it. Six slots is more than the app ever sends at once.
struct PendingData { String kind, body; };
static PendingData pendingData[6];
static int pendHead = 0, pendTail = 0;
static SemaphoreHandle_t pendLock = nullptr;

static void parkData(const String &kind, const String &body) {
  if (!pendLock) return;
  xSemaphoreTake(pendLock, portMAX_DELAY);
  int next = (pendTail + 1) % 6;
  if (next != pendHead) {                 // full: drop it rather than block the radio
    pendingData[pendTail].kind = kind;
    pendingData[pendTail].body = body;
    pendTail = next;
  } else {
    Serial.println("[ble] list queue full, dropped a write");
  }
  xSemaphoreGive(pendLock);
}
static unsigned long lastStatus = 0;
static String lastStatusText;
static int connections = 0;
static const uint16_t NO_CONN = 0xFFFF;
static volatile uint16_t phoneConn = NO_CONN;   // the connection paired with the PIN
static volatile bool slowParams = false;        // it's on the idle (slower) connection settings

// Connections that haven't finished PIN pairing yet. Anything still unpaired after
// UNPAIRED_KICK_MS is dropped, so a stray device can't sit on the clip and lock the phone out.
struct PendingConn { uint16_t handle; unsigned long since; };
static PendingConn pendingConns[4];
static const unsigned long UNPAIRED_KICK_MS = 45000;   // time to type the PIN

static void pendingAdd(uint16_t h) {
  for (auto &p : pendingConns) if (p.since == 0) { p.handle = h; p.since = millis() | 1; return; }
}
static void pendingRemove(uint16_t h) {
  for (auto &p : pendingConns) if (p.since && p.handle == h) p.since = 0;
}

static String charText(NimBLECharacteristic *c) {
  return String(c->getValue().c_str());
}

static void setText(NimBLECharacteristic *c, const String &s) {
  c->setValue((const uint8_t *)s.c_str(), s.length());
}

class ServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer *, NimBLEConnInfo &info) override {
    stateLock();
    connections++;
    stateRef().bleConnected = true;
    pendingAdd(info.getConnHandle());
    stateUnlock();
    // Keep advertising until this connection has paired with the PIN, so a stray device
    // that connects first can't hide the clip from your phone.
    NimBLEDevice::startAdvertising();
  }
  void onDisconnect(NimBLEServer *, NimBLEConnInfo &info, int) override {
    stateLock();
    pendingRemove(info.getConnHandle());
    if (info.getConnHandle() == phoneConn) { phoneConn = NO_CONN; slowParams = false; }
    AppState &s = stateRef();
    s.blePasskey = 0;
    connections = max(0, connections - 1);
    s.bleConnected = connections > 0;
    if (!s.bleConnected && s.appLinked) {
      // Phone gone (out of range, Bluetooth off): stop "playing" so the clip can
      // show the panda and go to sleep. The song stays for when it comes back.
      s.appLinked = false;
      s.playing = false;
    }
    stateUnlock();
    NimBLEDevice::startAdvertising();
  }
  // The phone asks for a PIN: show a fresh random one on the OLED.
  uint32_t onPassKeyDisplay() override {
    uint32_t pin = esp_random() % 1000000;
    stateLock(); stateRef().blePasskey = pin; stateUnlock();
    return pin;
  }
  void onAuthenticationComplete(NimBLEConnInfo &info) override {
    stateLock(); stateRef().blePasskey = 0; stateUnlock();
    NimBLEServer *server = NimBLEDevice::getServer();
    // Only accept a link that was paired with the PIN ("authenticated"). Plain encryption
    // isn't enough: a device with no keyboard can pair without the PIN ("Just Works").
    if (!info.isEncrypted() || !info.isAuthenticated()) {
      Serial.println("[ble] pairing without the PIN refused");
      server->disconnect(info.getConnHandle());
      return;
    }
    stateLock(); pendingRemove(info.getConnHandle()); stateUnlock();
    // The phone is in, so stop advertising and save power -- unless clip-to-clip hello is
    // on, when other clips still need to be able to see us.
    if (!settings.peerHello) NimBLEDevice::stopAdvertising();
    // Paired with the PIN: switch to a slow, low-power connection.
    phoneConn = info.getConnHandle();
    slowParams = false;
    server->updateConnParams(info.getConnHandle(), BLE_CONN_MIN_INTERVAL, BLE_CONN_MAX_INTERVAL,
                             BLE_CONN_LATENCY, BLE_CONN_TIMEOUT);
  }
};

#if WIFI_MODE
class WifiCallbacks : public NimBLECharacteristicCallbacks {
  void onRead(NimBLECharacteristic *c, NimBLEConnInfo &) override { setText(c, wifiListSsids('\n')); }
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &) override {
    String v = charText(c);
    int a = v.indexOf('\n');
    String cmd = a < 0 ? v : v.substring(0, a);
    String rest = a < 0 ? String() : v.substring(a + 1);
    bool ok = false;
    if (cmd == "add") {
      int b = rest.indexOf('\n');
      String ssid = b < 0 ? rest : rest.substring(0, b);
      String pass = b < 0 ? String() : rest.substring(b + 1);
      ok = wifiAdd(ssid.c_str(), pass.c_str());
    } else if (cmd == "del") {
      ok = wifiRemove(rest.c_str());
    }
    Serial.printf("[ble] wifi %s -> %s\n", cmd.c_str(), ok ? "ok" : "rejected");
    setText(c, wifiListSsids('\n'));   // don't leave the password sitting in the value
    if (ok) sendNetCommand(CMD_WIFI_CHANGED);
  }
};
#endif

class SettingsCallbacks : public NimBLECharacteristicCallbacks {
  void onRead(NimBLECharacteristic *c, NimBLEConnInfo &) override { setText(c, settingsToString()); }
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &) override {
    // The display picks up new values on its next frame. A rejected write changes
    // nothing; the app notices because reading back gives the old values.
    settingsApply(charText(c));
  }
};

class ControlCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &) override {
    String v = charText(c);
    v.trim();
    if (v == "toggle")       sendCommand(CMD_TOGGLE);
    else if (v == "play")    sendCommand(CMD_PLAY);
    else if (v == "pause")   sendCommand(CMD_PAUSE);
    else if (v == "next")    sendCommand(CMD_NEXT);
    else if (v == "prev")    sendCommand(CMD_PREV);
    else if (v == "refresh") sendCommand(CMD_REFRESH);
    else if (v == "ring")    sendCommand(CMD_RING);
    else if (v == "ringstop") sendCommand(CMD_RING_STOP);
    else if (v == "nightlight") sendCommand(CMD_NIGHT_LIGHT);
    else if (v == "sosok")   sendCommand(CMD_SOS_SENT);     // the app sent the SOS
    else if (v == "sosfail") sendCommand(CMD_SOS_FAILED);
  }
};

// Now playing from the app: newline-separated key=value pairs, any subset, e.g.
//   title=Song\nartist=Band\nnext=Other song\ndur=215000\npos=42000\nplay=1\napp=Spotify\npbat=81
//   time=1764331200   (the phone's local time in seconds, for the clock)
// "clear=1" means nothing is playing on the phone.
class NowPlayingCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &) override {
    String v = charText(c);
    String title, artist;
    bool haveTitle = false, haveArtist = false;

    stateLock();
    AppState &s = stateRef();
    int start = 0;
    while (start < (int)v.length()) {
      int end = v.indexOf('\n', start);
      if (end < 0) end = v.length();
      String line = v.substring(start, end);
      start = end + 1;
      int eq = line.indexOf('=');
      if (eq <= 0) continue;
      String k = line.substring(0, eq), val = line.substring(eq + 1);
      if (k == "title")       { title = val; haveTitle = true; }
      else if (k == "artist") { artist = val; haveArtist = true; }
      else if (k == "next")   toDisplayable(val.c_str(), s.nextTitle, sizeof(s.nextTitle));
      else if (k == "dur")    s.durationMs = max(0L, val.toInt());   // 0 = unknown length
      else if (k == "pos")    { s.progressMs = max(0L, val.toInt()); s.progressStamp = millis(); }
      else if (k == "play")   s.playing = val.toInt() == 1;
      else if (k == "app")    toDisplayable(val.c_str(), s.sourceApp, sizeof(s.sourceApp));
      else if (k == "pbat")   s.phoneBattery = constrain((int)val.toInt(), -1, 100);
      else if (k == "time")   clockSet((uint32_t)val.toInt());   // the phone's local time, for the panda's day
      else if (k == "steps")  { long n = val.toInt(); if (n >= 0) stepsFromPhone((uint32_t)n); }
      else if (k == "clear")  { s.hasTrack = false; s.playing = false; s.title[0] = s.artist[0] = s.nextTitle[0] = 0; s.artValid = false; }
    }
    if (haveTitle) {
      char t[sizeof(s.title)], a[sizeof(s.artist)];
      toDisplayable(title.c_str(), t, sizeof(t));
      toDisplayable(haveArtist ? artist.c_str() : s.artist, a, sizeof(a));
      if (strcmp(t, s.title) != 0 || strcmp(a, s.artist) != 0) {   // a new song
        strlcpy(s.title, t, sizeof(s.title));
        strlcpy(s.artist, a, sizeof(s.artist));
        s.trackVersion++;
        // Keep the art: the app sends the cover for every new song (an empty one if the
        // song has none), and it can arrive just before or just after the title.
      }
      s.hasTrack = true;
    }
    stateUnlock();
  }
};

// Album art from the app: exactly ART_SIZE*ART_SIZE/8 bytes, rows top to bottom,
// 4 bytes per row, most significant bit = leftmost pixel, 1 = lit. Anything else clears it.
class ArtCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &) override {
    NimBLEAttValue v = c->getValue();
    stateLock();
    AppState &s = stateRef();
    if (v.size() == sizeof(s.art)) {
      memcpy(s.art, v.data(), sizeof(s.art));
      s.artValid = true;
    } else {
      s.artValid = false;
    }
    stateUnlock();
  }
};

// Lists and messages from the app. The first line says what the rest is:
//   kind=reminders / habits / cards  -> replaces that list (see reminders.h, habits.h, cards.h)
//   kind=cards+ -> adds more cards (one write holds about 500 characters)
//   kind=note   -> from=, text=, heart=  (a note from the family: the clip shows it)
//   kind=weather-> cond=rain;temp=23;max=28;tip=Take an umbrella
//   kind=steps  -> n=4213
//   kind=get    -> what=reminders|habits|cards|notes|settings: the clip puts that list in
//                  this characteristic's value, for the app to read back
class DataCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &) override {
    String v = charText(c);
    int nl = v.indexOf('\n');
    String head = (nl < 0 ? v : v.substring(0, nl));
    String body = nl < 0 ? String() : v.substring(nl + 1);
    head.trim();
    if (!head.startsWith("kind=")) return;
    String kind = head.substring(5);
    kind.trim();
    if (kind == "reminders" || kind == "habits" || kind == "cards" || kind == "cards+" ||
        kind == "note") {
      parkData(kind, body);                            // applied by the loop (bleProcessData)
    } else if (kind == "weather") {
      stateLock();
      AppState &s = stateRef();
      int start = 0;
      while (start < (int)body.length()) {
        int end = body.indexOf('\n', start);
        if (end < 0) end = body.length();
        String line = body.substring(start, end);
        start = end + 1;
        int eq = line.indexOf('=');
        if (eq <= 0) continue;
        String k = line.substring(0, eq), val = line.substring(eq + 1);
        if (k == "cond")      strlcpy(s.wxCond, val.c_str(), sizeof(s.wxCond));
        else if (k == "temp") s.wxTemp = constrain((int)val.toInt(), -99, 99);
        else if (k == "max")  s.wxMax = constrain((int)val.toInt(), -99, 99);
        else if (k == "tip")  toDisplayable(val.c_str(), s.wxTip, sizeof(s.wxTip));
      }
      s.wxAt = (uint32_t)time(nullptr);
      stateUnlock();
    } else if (kind == "steps") {
      int eq = body.indexOf("n=");
      if (eq >= 0) {
        long n = body.substring(eq + 2).toInt();
        if (n >= 0) stepsFromPhone((uint32_t)n);
      }
    } else if (kind == "get") {
      String what = body;
      what.replace("what=", "");
      what.trim();
      String out;
      if (what == "reminders")     out = remindersToString();
      else if (what == "habits")   out = habitsToString();
      else if (what == "settings") out = settingsToString();
      else if (what == "notes") {
        for (int i = 0; i < noteCount(); i++) {
          Note n;
          if (!noteGet(i, n)) continue;
          if (out.length()) out += '\n';
          out += String(i) + "=" + n.from + "|" + n.text;
        }
      } else if (what == "cards") {
        for (int i = 0; i < cardCount(); i++) {
          if (out.length()) out += '\n';
          out += String(cardQuestion(i)) + "|" + cardAnswer(i);
        }
      }
      setText(c, out);
    }
  }
};

class EventCallbacks : public NimBLECharacteristicCallbacks {
  void onSubscribe(NimBLECharacteristic *, NimBLEConnInfo &info, uint16_t subValue) override {
    if (subValue && !info.isAuthenticated()) return;
    eventListening = subValue != 0;
  }
};

class ButtonsCallbacks : public NimBLECharacteristicCallbacks {
  void onSubscribe(NimBLECharacteristic *, NimBLEConnInfo &info, uint16_t subValue) override {
    if (subValue && !info.isAuthenticated()) return;   // only a PIN-paired phone counts
    stateLock(); stateRef().appLinked = subValue != 0; stateUnlock();
    Serial.printf("[ble] app %s\n", subValue ? "linked" : "unlinked");
  }
};

static String statusText() {
  AppState st = stateGet();
  String s;
  s.reserve(512);
  s += "fw=" FW_VERSION "\n";
  s += "mode=" + String(WIFI_MODE ? "wifi" : "ble") + "\n";
  s += "bat=" + String(batteryPercent()) + "\n";
  s += "mv=" + String(batteryMv()) + "\n";
  s += "usb=" + String(batteryOnUsb() ? 1 : 0) + "\n";
#if WIFI_MODE
  static const char *wifiNames[] = {"setup", "connecting", "connected", "failed"};
  static const char *spotNames[] = {"idle", "ok", "auth_failed", "error"};
  s += "wifi=" + String(wifiNames[st.wifi]) + "\n";
  s += "ssid=" + String(st.ssid) + "\n";
  s += "ip=" + String(st.ip) + "\n";
  s += "spotify=" + String(spotNames[st.spotify]) + "\n";
#endif
  s += "name=" + String(settings.clipName) + "\n";
  s += "steps=" + String(stepsToday()) + "\n";
  s += "goal=" + String(settings.stepGoal) + "\n";
  s += "streak=" + String(outfitStreak()) + "\n";
  s += "outfit=" + String(outfitName(outfitNow())) + "\n";
  s += "notes=" + String(notesUnread()) + "\n";
  s += "quiet=" + String(soundQuietNow() ? 1 : 0) + "\n";
  s += "busy=" + String(settings.busy ? 1 : 0) + "\n";
  s += "app=" + String(st.appLinked ? 1 : 0) + "\n";
  s += "playing=" + String(st.playing ? 1 : 0) + "\n";
  s += "title=" + String(st.title) + "\n";
  s += "artist=" + String(st.artist) + "\n";
  s += "next=" + String(st.nextTitle);
  if (s.length() > 500) s = s.substring(0, 500);   // a characteristic holds at most 512 bytes
  return s;
}

void bleBegin() {
  pendLock = xSemaphoreCreateMutex();
  NimBLEDevice::init(settings.clipName[0] ? settings.clipName : DEVICE_NAME);
  NimBLEDevice::setMTU(247);
  NimBLEDevice::setPower(BLE_TX_POWER_DBM);   // the phone is close: no need for full power   // a whole now-playing update fits in one or two packets
  // Bonding + PIN (shown on the OLED) + LE Secure Connections, so nobody nearby can
  // read what you're playing, change settings or skip your songs.
  NimBLEDevice::setSecurityAuth(true, true, true);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);

  NimBLEServer *server = NimBLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());
  NimBLEService *svc = server->createService(BLE_SVC_UUID);

  const uint32_t secureW = NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_ENC | NIMBLE_PROPERTY::WRITE_AUTHEN;
  const uint32_t secureRW = secureW | NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::READ_ENC | NIMBLE_PROPERTY::READ_AUTHEN;
  // Order matters: Android remembers the layout of a paired clip, so new characteristics
  // always go at the END (the Wi-Fi one last), or switching builds would shift the others.
  const uint32_t secureRN = NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::READ_ENC | NIMBLE_PROPERTY::READ_AUTHEN |
                            NIMBLE_PROPERTY::NOTIFY;
  svc->createCharacteristic(BLE_SETTINGS_UUID, secureRW, 256)->setCallbacks(new SettingsCallbacks());
  svc->createCharacteristic(BLE_CONTROL_UUID, secureW, 16)->setCallbacks(new ControlCallbacks());
  statusChar = svc->createCharacteristic(BLE_STATUS_UUID, secureRN, 512);
  setText(statusChar, statusText());
  svc->createCharacteristic(BLE_NOW_UUID, secureW, 512)->setCallbacks(new NowPlayingCallbacks());
  svc->createCharacteristic(BLE_ART_UUID, secureW, ART_SIZE * ART_SIZE / 8)->setCallbacks(new ArtCallbacks());
  buttonsChar = svc->createCharacteristic(BLE_BUTTONS_UUID, secureRN, 16);
  buttonsChar->setCallbacks(new ButtonsCallbacks());
  svc->createCharacteristic(BLE_DATA_UUID, secureRW, 512)->setCallbacks(new DataCallbacks());
  eventChar = svc->createCharacteristic(BLE_EVENT_UUID, secureRN, 32);
  eventChar->setCallbacks(new EventCallbacks());
#if WIFI_MODE
  svc->createCharacteristic(BLE_WIFI_UUID, secureRW, 256)->setCallbacks(new WifiCallbacks());
#endif
  svc->start();

  NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
  adv->setName(settings.clipName[0] ? settings.clipName : DEVICE_NAME);
  adv->addServiceUUID(BLE_SVC_UUID);
  adv->enableScanResponse(true);
  adv->setMinInterval(BLE_ADV_MIN_INTERVAL);
  adv->setMaxInterval(BLE_ADV_MAX_INTERVAL);
  adv->start();
  Serial.printf("[ble] advertising as %s\n", settings.clipName);
}

bool bleHasBonds() { return NimBLEDevice::getNumBonds() > 0; }

void bleSetIdle(bool idle) {
  uint16_t h = phoneConn;
  if (h == NO_CONN || idle == slowParams) return;
  slowParams = idle;
  if (idle) NimBLEDevice::getServer()->updateConnParams(h, BLE_IDLE_MIN_INTERVAL, BLE_IDLE_MAX_INTERVAL, BLE_IDLE_LATENCY, BLE_CONN_TIMEOUT);
  else      NimBLEDevice::getServer()->updateConnParams(h, BLE_CONN_MIN_INTERVAL, BLE_CONN_MAX_INTERVAL, BLE_CONN_LATENCY, BLE_CONN_TIMEOUT);
  Serial.printf("[ble] %s connection\n", idle ? "idle (slow)" : "fast");
}

bool bleSendEvent(const char *event) {
  if (!eventChar || !eventListening) return false;
  setText(eventChar, String(event));
  return eventChar->notify();
}

bool bleSendToPhone(Command c) {
  if (!buttonsChar || !stateGet().appLinked) return false;
  static const char *names[] = {"toggle", "play", "pause", "next", "prev", "refresh"};
  if (c > CMD_REFRESH) return false;
  setText(buttonsChar, names[c]);
  return buttonsChar->notify();
}

// Drop connections that never paired with the PIN.
static void kickUnpaired() {
  uint16_t kick[4];
  int n = 0;
  stateLock();
  for (auto &p : pendingConns) {
    if (p.since && millis() - p.since > UNPAIRED_KICK_MS) { kick[n++] = p.handle; p.since = 0; }
  }
  stateUnlock();
  NimBLEServer *server = NimBLEDevice::getServer();
  for (int i = 0; i < n; i++) {
    Serial.println("[ble] dropping a connection that never paired");
    server->disconnect(kick[i]);
  }
}

// Applies the lists the phone sent, on the main loop's task.
void bleProcessData() {
  if (!pendLock) return;
  for (;;) {
    String kind, body;
    xSemaphoreTake(pendLock, portMAX_DELAY);
    bool have = pendHead != pendTail;
    if (have) {
      kind = pendingData[pendHead].kind;
      body = pendingData[pendHead].body;
      pendingData[pendHead].body = String();           // let the memory go
      pendHead = (pendHead + 1) % 6;
    }
    xSemaphoreGive(pendLock);
    if (!have) return;
    if (kind == "reminders")   remindersApply(body);
    else if (kind == "habits") habitsApply(body);
    else if (kind == "cards")  cardsApply(body);
    else if (kind == "cards+") cardsAppend(body);
    else if (kind == "note")   noteAdd(body);          // the loop then shows it
  }
}

void bleUpdate() {
  kickUnpaired();
  // Clip-to-clip hello needs the clip to keep advertising, even with the phone connected.
  if (settings.peerHello && !NimBLEDevice::getAdvertising()->isAdvertising())
    NimBLEDevice::startAdvertising();
  if (!statusChar || millis() - lastStatus < 2000) return;
  lastStatus = millis();
  String s = statusText();
  if (s == lastStatusText) return;
  lastStatusText = s;
  setText(statusChar, s);
  statusChar->notify();   // the page re-reads the full value when notified
}
