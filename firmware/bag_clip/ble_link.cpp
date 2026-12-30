#include "ble_link.h"
#include <NimBLEDevice.h>
#include "config.h"
#include "settings.h"
#include "battery.h"
#include "pet.h"
#include "reminders.h"
#include "ota.h"

static NimBLECharacteristic *statusChar = nullptr;
static NimBLECharacteristic *buttonsChar = nullptr;
static NimBLECharacteristic *otaStatusChar = nullptr;
static bool otaFastLink = false;               // the firmware update asked for the fast link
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
    const bool wasPhone = info.getConnHandle() == phoneConn;
    if (wasPhone) { phoneConn = NO_CONN; slowParams = false; }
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
    if (wasPhone) otaConnectionLost();   // an update in progress is dropped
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
    NimBLEDevice::stopAdvertising();   // the phone is in; saves power
    // Paired with the PIN: switch to a slow, low-power connection.
    phoneConn = info.getConnHandle();
    slowParams = false;
    server->updateConnParams(info.getConnHandle(), BLE_CONN_MIN_INTERVAL, BLE_CONN_MAX_INTERVAL,
                             BLE_CONN_LATENCY, BLE_CONN_TIMEOUT);
  }
};


// The app's reminder list (see reminders.h). The whole list is sent each time, so a reminder
// that's gone from the app is gone from the clip too.
class RemindersCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &) override { remindersSet(charText(c).c_str()); }
};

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

// The new firmware image (ota.cpp). Only a PIN-paired phone can write here (secure characteristic).
class OtaCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &) override {
    NimBLEAttValue v = c->getValue();
    otaCommand(v.data(), v.size());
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
  s.reserve(320);
  s += "fw=" FW_VERSION "\n";
  s += "mode=ble\n";
  s += "bat=" + String(batteryPercent()) + "\n";
  s += "mv=" + String(batteryMv()) + "\n";
  s += "usb=" + String(batteryOnUsb() ? 1 : 0) + "\n";
  s += "app=" + String(st.appLinked ? 1 : 0) + "\n";
  s += "playing=" + String(st.playing ? 1 : 0) + "\n";
  s += "title=" + String(st.title) + "\n";
  s += "artist=" + String(st.artist) + "\n";
  s += "next=" + String(st.nextTitle) + "\n";
  s += String("oled=") + OTA_OLED_NAME;
  return s;
}

void bleBegin() {
  NimBLEDevice::init(DEVICE_NAME);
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
  // always go at the END, so the layout the phone knows doesn't move.
  const uint32_t secureRN = NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::READ_ENC | NIMBLE_PROPERTY::READ_AUTHEN |
                            NIMBLE_PROPERTY::NOTIFY;
  svc->createCharacteristic(BLE_SETTINGS_UUID, secureRW, 128)->setCallbacks(new SettingsCallbacks());
  svc->createCharacteristic(BLE_CONTROL_UUID, secureW, 16)->setCallbacks(new ControlCallbacks());
  statusChar = svc->createCharacteristic(BLE_STATUS_UUID, secureRN, 512);
  setText(statusChar, statusText());
  svc->createCharacteristic(BLE_NOW_UUID, secureW, 512)->setCallbacks(new NowPlayingCallbacks());
  svc->createCharacteristic(BLE_ART_UUID, secureW, ART_SIZE * ART_SIZE / 8)->setCallbacks(new ArtCallbacks());
  buttonsChar = svc->createCharacteristic(BLE_BUTTONS_UUID, secureRN, 16);
  buttonsChar->setCallbacks(new ButtonsCallbacks());
  // Added last, so the layout the phone knows doesn't move.
  svc->createCharacteristic(BLE_REMINDERS_UUID, secureW, 512)->setCallbacks(new RemindersCallbacks());
  // Firmware update (ota.cpp): added last, like the rest.
  svc->createCharacteristic(BLE_OTA_UUID, secureW, 256)->setCallbacks(new OtaCallbacks());
  otaStatusChar = svc->createCharacteristic(BLE_OTA_STATUS_UUID, secureRN, 40);
  setText(otaStatusChar, otaStatusText());
  svc->start();
  Serial.println(otaMarker());

  NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
  adv->setName(DEVICE_NAME);
  adv->addServiceUUID(BLE_SVC_UUID);
  adv->enableScanResponse(true);
  adv->setMinInterval(BLE_ADV_MIN_INTERVAL);
  adv->setMaxInterval(BLE_ADV_MAX_INTERVAL);
  adv->start();
  Serial.println("[ble] advertising as " DEVICE_NAME);
}

bool bleHasBonds() { return NimBLEDevice::getNumBonds() > 0; }

void bleSetIdle(bool idle) {
  uint16_t h = phoneConn;
  if (h == NO_CONN || idle == slowParams || otaFastLink) return;
  slowParams = idle;
  if (idle) NimBLEDevice::getServer()->updateConnParams(h, BLE_IDLE_MIN_INTERVAL, BLE_IDLE_MAX_INTERVAL, BLE_IDLE_LATENCY, BLE_CONN_TIMEOUT);
  else      NimBLEDevice::getServer()->updateConnParams(h, BLE_CONN_MIN_INTERVAL, BLE_CONN_MAX_INTERVAL, BLE_CONN_LATENCY, BLE_CONN_TIMEOUT);
  Serial.printf("[ble] %s connection\n", idle ? "idle (slow)" : "fast");
}

void bleOtaStatus(const String &s) {
  if (!otaStatusChar) return;
  setText(otaStatusChar, s);
  otaStatusChar->notify();
}

void bleOtaLink(bool fast) {
  uint16_t h = phoneConn;
  otaFastLink = fast;
  if (h == NO_CONN) return;
  if (fast) {
    slowParams = false;
    NimBLEDevice::getServer()->updateConnParams(h, BLE_OTA_INTERVAL, BLE_OTA_INTERVAL, 0, BLE_CONN_TIMEOUT);
  } else {
    NimBLEDevice::getServer()->updateConnParams(h, BLE_CONN_MIN_INTERVAL, BLE_CONN_MAX_INTERVAL, BLE_CONN_LATENCY, BLE_CONN_TIMEOUT);
  }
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

void bleUpdate() {
  kickUnpaired();
  if (!statusChar || millis() - lastStatus < 2000) return;
  lastStatus = millis();
  String s = statusText();
  if (s == lastStatusText) return;
  lastStatusText = s;
  setText(statusChar, s);
  statusChar->notify();   // the page re-reads the full value when notified
}
