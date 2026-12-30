#include "ota.h"
#include <Update.h>
#include "config.h"
#include "state.h"
#include "ble_link.h"

// Request codes (first byte of each write to the OTA characteristic). Layout in PROJECT.md.
#define OTA_OP_BEGIN   0x01   // [op][size u32 LE][crc32 u32 LE]
#define OTA_OP_DATA    0x02   // [op][offset u32 LE][bytes...]
#define OTA_OP_FINISH  0x03   // [op][crc32 u32 LE]: the whole image has been sent
#define OTA_OP_ABORT   0x04   // [op]: stop, keep the current firmware

// The phone reads this from the .bin file to make sure it is a Bag Clip image for this screen.
// The string is referenced by otaMarker(), so the linker keeps it in the image.
static const char kOtaMarker[] = "BAGCLIP-OTA fw=" FW_VERSION " oled=" OTA_OLED_NAME;

// Everything below is guarded by stateLock(). The Bluetooth task sets requests, the main
// loop does the flash work (Update.begin erases the partition, which takes seconds).
enum OtaPhase : uint8_t { PH_IDLE, PH_ERASING, PH_RECEIVING, PH_CHECKING, PH_DONE, PH_FAILED };
static OtaPhase phase = PH_IDLE;
static String status = "idle";
static uint32_t declSize = 0, declCrc = 0;     // from the BEGIN request
static uint32_t received = 0;                   // bytes written so far
static uint32_t crcRun = 0xFFFFFFFFUL;          // running CRC-32 (inverted form)
static uint32_t lastReported = 0;               // received, at the last status text
static uint32_t finishCrc = 0;                  // from the FINISH request
static bool reqBegin = false, reqFinish = false, reqAbort = false;
static bool updating = false;                   // the loop has an Update in progress
static unsigned long restartAt = 0;

static uint32_t le32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

// Standard CRC-32 (zlib / java.util.zip.CRC32), bit by bit: small and fast enough for ~1 MB.
static uint32_t crcUpdate(uint32_t crc, const uint8_t *p, size_t n) {
  for (size_t i = 0; i < n; i++) {
    crc ^= p[i];
    for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320UL & (0U - (crc & 1U)));
  }
  return crc;
}

// ESP32-C3 image header: magic 0xE9, chip id (u16 at byte 12) 5. Stops a file for another chip.
static bool looksLikeC3Image(const uint8_t *p, size_t n) {
  return n >= 16 && p[0] == 0xE9 && p[12] == 0x05 && p[13] == 0x00;
}

static bool runningLocked() { return phase == PH_ERASING || phase == PH_RECEIVING || phase == PH_CHECKING; }

static void setStatusLocked(const String &s) {
  status = s;
  bleOtaStatus(s);
}

static void failLocked(const char *why) {
  phase = PH_FAILED;
  reqBegin = false;
  reqFinish = false;
  if (updating) reqAbort = true;   // the loop closes the flash update
  setStatusLocked(String("err ") + why);
  Serial.printf("[ota] failed: %s\n", why);
}

void otaCommand(const uint8_t *d, size_t n) {
  if (n == 0) return;
  stateLock();
  switch (d[0]) {
    case OTA_OP_BEGIN:
      if (runningLocked()) break;               // one update at a time
      if (n != 9) { failLocked("bad request"); break; }
      {
        uint32_t size = le32(d + 1);
        if (size < 1024 || size > OTA_MAX_IMAGE_BYTES) { failLocked("bad size"); break; }
        declSize = size;
        declCrc = le32(d + 5);
        received = 0;
        lastReported = 0;
        crcRun = 0xFFFFFFFFUL;
        reqBegin = true;
        phase = PH_ERASING;
        setStatusLocked("erasing");
      }
      break;

    case OTA_OP_DATA:
      if (phase != PH_RECEIVING) break;         // ignored unless the update is running
      if (n < 6) { failLocked("bad data"); break; }
      {
        uint32_t offset = le32(d + 1);
        const uint8_t *p = d + 5;
        size_t len = n - 5;
        if (offset != received) { failLocked("out of order"); break; }
        if ((uint64_t)received + len > declSize) { failLocked("too long"); break; }
        if (offset == 0 && !looksLikeC3Image(p, len)) { failLocked("not an ESP32-C3 image"); break; }
        if (Update.write((uint8_t *)p, len) != len) { failLocked("flash write"); break; }
        crcRun = crcUpdate(crcRun, p, len);
        received += len;
        if (received - lastReported >= 32768) {
          lastReported = received;
          setStatusLocked("receiving " + String(received));
        }
      }
      break;

    case OTA_OP_FINISH:
      if (phase != PH_RECEIVING) break;
      if (n != 5) { failLocked("bad finish"); break; }
      finishCrc = le32(d + 1);
      phase = PH_CHECKING;
      reqFinish = true;
      setStatusLocked("checking");
      break;

    case OTA_OP_ABORT:
      if (runningLocked()) {
        if (updating) reqAbort = true;
        reqBegin = false;
        reqFinish = false;
        phase = PH_IDLE;
        setStatusLocked("idle");
      }
      break;

    default:
      break;   // unknown request: ignored
  }
  stateUnlock();
}

void otaConnectionLost() {
  stateLock();
  if (runningLocked()) {
    // Half an image is useless: drop it and keep the current firmware.
    if (updating) reqAbort = true;
    reqBegin = false;
    reqFinish = false;
    phase = PH_IDLE;
    setStatusLocked("idle");
    Serial.println("[ota] phone disconnected: update abandoned");
  }
  stateUnlock();
}

bool otaBusy() {
  stateLock();
  bool busy = runningLocked() || phase == PH_DONE;   // DONE: waiting to reboot
  stateUnlock();
  return busy;
}

String otaStatusText() {
  stateLock();
  String s = status;
  stateUnlock();
  return s;
}

const char *otaMarker() { return kOtaMarker; }

void otaUpdate() {
  stateLock();
  bool doAbort = reqAbort;
  bool doBegin = reqBegin;
  bool doFinish = reqFinish;
  reqAbort = false;
  reqBegin = false;
  reqFinish = false;
  uint32_t size = declSize;
  stateUnlock();

  if (doAbort) {
    // Only an Update that is open needs closing; the running firmware is untouched.
    stateLock();
    bool wasUpdating = updating;
    updating = false;
    stateUnlock();
    if (wasUpdating) {
      Update.abort();
      bleOtaLink(false);
    }
  }

  if (doBegin) {
    // Erasing the partition takes seconds: this runs here, not in the Bluetooth task.
    bool ok = Update.begin(size, U_FLASH);
    bool started = false;
    stateLock();
    if (ok && phase == PH_ERASING) {
      phase = PH_RECEIVING;
      updating = true;
      setStatusLocked("ready");
      started = true;
    } else if (ok) {
      Update.abort();                           // cancelled while it was erasing
    } else if (phase == PH_ERASING) {
      failLocked("no room for it");
    }
    stateUnlock();
    if (started) {
      bleOtaLink(true);                         // faster link while the image is sent
      stateToast("Updating clip");
      Serial.printf("[ota] receiving %lu bytes\n", (unsigned long)size);
    }
  }

  if (doFinish) {
    stateLock();
    uint32_t got = received;
    uint32_t have = ~crcRun;
    uint32_t want = finishCrc;
    stateUnlock();

    bool finished = false;
    const char *why = nullptr;
    if (got != size) why = "short image";
    else if (have != want) why = "crc mismatch";
    else if (!(finished = Update.end(true))) why = "bad image";   // also sets it as the boot firmware
    if (!finished) Update.abort();

    stateLock();
    updating = false;
    if (finished) {
      phase = PH_DONE;
      restartAt = millis() + 1500;              // let the "done" reading reach the phone
      setStatusLocked("done");
    } else {
      phase = PH_FAILED;
      setStatusLocked(String("err ") + why);
      Serial.printf("[ota] failed: %s\n", why);
    }
    stateUnlock();
    bleOtaLink(false);
    if (finished) stateToast("Update done");
  }

  stateLock();
  bool reboot = phase == PH_DONE && (long)(millis() - restartAt) >= 0;
  stateUnlock();
  if (reboot) {
    Serial.println("[ota] rebooting into the new firmware");
    ESP.restart();
  }
}
