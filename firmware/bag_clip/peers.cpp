#include "peers.h"
#include "config.h"
#include "settings.h"
#include "ble_link.h"
#include <NimBLEDevice.h>

static const int REMEMBER = 4;                 // clips we remember, so we don't say hello twice
struct Seen { uint8_t addr[6]; uint32_t at; };  // at = millis()/1000, 0 = empty
static Seen seen[REMEMBER];
static volatile bool pending = false;
static char pendingName[13] = "";
static unsigned long lastScan = 0;
static bool scanning = false;

static bool sameAddr(const uint8_t *a, const uint8_t *b) { return memcmp(a, b, 6) == 0; }

// True if we greeted this clip less than PEER_QUIET_MIN ago; otherwise remembers it.
static bool greetedRecently(const uint8_t *addr) {
  uint32_t now = millis() / 1000;
  int oldest = 0;
  for (int i = 0; i < REMEMBER; i++) {
    if (seen[i].at && sameAddr(seen[i].addr, addr)) {
      if (now - seen[i].at < (uint32_t)PEER_QUIET_MIN * 60UL) return true;
      seen[i].at = now;
      return false;
    }
    if (seen[i].at < seen[oldest].at) oldest = i;
  }
  memcpy(seen[oldest].addr, addr, 6);
  seen[oldest].at = now;
  return false;
}

class ScanCallbacks : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice *dev) override {
    if (pending) return;
    if (!dev->isAdvertisingService(NimBLEUUID(BLE_SVC_UUID))) return;   // not a Bag Clip
    const uint8_t *addr = dev->getAddress().getVal();
    if (greetedRecently(addr)) return;
    std::string name = dev->getName();
    strlcpy(pendingName, name.empty() ? "a clip" : name.c_str(), sizeof(pendingName));
    pending = true;
  }
  void onScanEnd(const NimBLEScanResults &, int) override { scanning = false; }
};

static ScanCallbacks scanCallbacks;

void peersBegin() {
  NimBLEScan *scan = NimBLEDevice::getScan();
  scan->setScanCallbacks(&scanCallbacks, false);
  scan->setActiveScan(true);                   // ask for the name
  scan->setInterval(100);
  scan->setWindow(80);
  scan->setMaxResults(0);                      // callbacks only, no list to keep in RAM
}

void peersUpdate(bool quiet) {
  if (!settings.peerHello || settings.busy) {
    if (scanning) { NimBLEDevice::getScan()->stop(); scanning = false; }
    return;
  }
  if (scanning || pending || !quiet) return;
  if (lastScan && millis() - lastScan < (unsigned long)PEER_SCAN_EVERY_S * 1000UL) return;
  lastScan = millis();
  scanning = NimBLEDevice::getScan()->start(PEER_SCAN_S * 1000, false, true);
}

bool peersHello(char *name, size_t len) {
  if (!pending) return false;
  strlcpy(name, pendingName, len);
  pending = false;
  return true;
}
