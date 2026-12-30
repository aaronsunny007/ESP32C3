// Drives the real firmware/bag_clip/ota.cpp through the phone's protocol on the host.
// Run it with firmware/ota_host_test/run.sh (see there).
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include "Arduino.h"
#include "Update.h"
#include "ota.h"
#include "ble_link.h"

// ---- stand-ins for the parts of the clip this test doesn't model ----
void stateLock() {}
void stateUnlock() {}
void stateToast(const char *) {}
static String lastStatusFromBle;
static int bleLinkFastCalls = 0, bleLinkSlowCalls = 0;
void bleOtaStatus(const String &s) { lastStatusFromBle = s; }
void bleOtaLink(bool fast) { if (fast) bleLinkFastCalls++; else bleLinkSlowCalls++; }

static int failures = 0, checks = 0;
#define CHECK(cond) do { checks++; if (!(cond)) { failures++; printf("FAIL line %d: %s\n", __LINE__, #cond); } } while (0)

static void put32(uint8_t *p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }

static void begin(uint32_t size, uint32_t crc) {
  uint8_t r[9]; r[0] = 0x01; put32(r + 1, size); put32(r + 5, crc);
  otaCommand(r, sizeof r);
}
static void data(uint32_t off, const uint8_t *p, size_t n) {
  std::vector<uint8_t> r(5 + n); r[0] = 0x02; put32(r.data() + 1, off);
  for (size_t i = 0; i < n; i++) r[5 + i] = p[i];
  otaCommand(r.data(), r.size());
}
static void finish(uint32_t crc) { uint8_t r[5]; r[0] = 0x03; put32(r + 1, crc); otaCommand(r, sizeof r); }
static void abortReq() { uint8_t r[1] = {0x04}; otaCommand(r, 1); }
static std::string st() { return otaStatusText().s; }

int main(int argc, char **argv) {
  if (argc < 3) { printf("usage: test_ota <bin> <crc>\n"); return 2; }
  std::ifstream f(argv[1], std::ios::binary);
  std::vector<uint8_t> img((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  const uint32_t crc = (uint32_t)strtoul(argv[2], nullptr, 10);
  printf("image %zu bytes, crc %u\n", img.size(), crc);

  // ---- A: happy path with the real image ----
  CHECK(st() == "idle");
  begin(img.size(), crc);
  CHECK(st() == "erasing");
  CHECK(!Update.open);
  otaUpdate();                                  // loop: erase
  CHECK(Update.open);
  CHECK(st() == "ready");
  CHECK(bleLinkFastCalls == 1);
  CHECK(otaBusy());
  for (size_t off = 0; off < img.size(); off += 200) {
    size_t n = img.size() - off < 200 ? img.size() - off : 200;
    data((uint32_t)off, img.data() + off, n);
  }
  CHECK(Update.flash == img);                   // every byte landed, in order
  CHECK(st().rfind("receiving", 0) == 0);       // progress text was updated along the way
  finish(crc);
  CHECK(st() == "checking");
  otaUpdate();                                  // loop: check and finish
  CHECK(st() == "done");
  CHECK(!Update.open && Update.aborts == 0);    // ended, not aborted
  CHECK(bleLinkSlowCalls == 1);                 // link back to normal
  CHECK(otaBusy());                             // still busy: waiting to reboot
  CHECK(!ESP.restarted);
  test_millis = 1000; otaUpdate();
  CHECK(!ESP.restarted);                        // not yet: lets the "done" reading reach the phone
  test_millis = 1600; otaUpdate();
  CHECK(ESP.restarted);
  printf("A happy path: %s\n", failures ? "see FAILs" : "ok");

  // ---- B: each refusal leaves the clip idle and the old firmware alone ----
  auto reset = [] { abortReq(); otaUpdate(); ESP.restarted = false; test_millis = 0; };
  {
    reset();
    std::vector<uint8_t> wrongChip = img;
    wrongChip[12] = 0x09;                        // ESP32-S3
    begin(wrongChip.size(), crc);
    otaUpdate();
    data(0, wrongChip.data(), 200);
    CHECK(st() == "err not an ESP32-C3 image");
    otaUpdate();
    CHECK(!Update.open && Update.aborts >= 1);   // the open flash update is closed
    printf("B wrong chip: %s\n", st().c_str());
  }
  {
    reset();
    begin(img.size(), crc ^ 1);                  // wrong checksum announced
    otaUpdate();
    for (size_t off = 0; off < img.size(); off += 200) data((uint32_t)off, img.data() + off, img.size() - off < 200 ? img.size() - off : 200);
    finish(crc ^ 1);
    otaUpdate();
    CHECK(st() == "err crc mismatch");
    CHECK(!Update.open && !ESP.restarted);       // never reboots into a bad image
    printf("B crc mismatch: %s\n", st().c_str());
  }
  {
    reset();
    begin(img.size(), crc);
    otaUpdate();
    data(0, img.data(), 200);
    data(400, img.data() + 400, 200);            // skipped 200..399
    CHECK(st() == "err out of order");
    otaUpdate();
    CHECK(!Update.open);
    printf("B out of order: %s\n", st().c_str());
  }
  {
    reset();
    begin(img.size(), crc);
    otaUpdate();
    data(0, img.data(), 200);
    finish(crc);                                  // announced complete, but only 200 bytes sent
    otaUpdate();
    CHECK(st() == "err short image");
    CHECK(!Update.open && !ESP.restarted);
    printf("B short image: %s\n", st().c_str());
  }
  {
    reset();
    begin(img.size(), crc);
    otaUpdate();
    data(0, img.data(), 200);
    abortReq();
    CHECK(st() == "idle");
    otaUpdate();
    CHECK(!Update.open && Update.aborts >= 1);
    CHECK(!ESP.restarted);
    printf("B phone cancels: %s\n", st().c_str());
  }
  {
    reset();
    begin(img.size(), crc);
    otaUpdate();
    data(0, img.data(), 200);
    otaConnectionLost();                          // phone walks out of range
    CHECK(st() == "idle");
    otaUpdate();
    CHECK(!Update.open && Update.aborts >= 1);
    CHECK(!otaBusy());
    printf("B connection lost: idle, flash closed\n");
  }
  {
    reset();
    begin(img.size(), crc);
    otaUpdate();
    begin(img.size(), crc);                       // a second BEGIN while receiving: ignored
    CHECK(st() == "ready");
    CHECK(Update.open);
    abortReq(); otaUpdate();
  }
  {
    reset();
    begin(img.size(), crc);
    data(0, img.data(), 200);                     // data before the clip is ready: ignored
    CHECK(st() == "erasing");
    otaUpdate();
    CHECK(st() == "ready");
    CHECK(Update.flash.empty());
    abortReq(); otaUpdate();
    printf("B data before ready: ignored\n");
  }
  {
    reset();
    begin(0, crc);                                // too small
    CHECK(st() == "err bad size");
    begin(0x1E0001, crc);                         // one byte bigger than the partition
    CHECK(st() == "err bad size");
    printf("B bad sizes: refused\n");
  }
  {
    reset();
    Update.beginOk = false;                       // the spare partition can't take it
    begin(img.size(), crc);
    otaUpdate();
    CHECK(st() == "err no room for it");
    CHECK(!Update.open);
    Update.beginOk = true;
    printf("B no room: %s\n", st().c_str());
  }
  {
    reset();
    begin(img.size(), crc);
    otaUpdate();
    std::vector<uint8_t> tooLong(img.size() + 1, 0xAA);
    tooLong[0] = 0xE9; tooLong[12] = 5;
    // one write that runs past the announced size
    data(0, tooLong.data(), tooLong.size());
    CHECK(st() == "err too long");
    otaUpdate();
    CHECK(!Update.open);
    printf("B too long: %s\n", st().c_str());
  }
  {
    reset();
    begin(img.size(), crc);
    otaUpdate();
    finish(crc);                                  // FINISH with nothing sent: ignored while receiving? (it is not "done" yet)
    CHECK(st() == "checking" || st().rfind("err", 0) == 0);
    otaUpdate();
    CHECK(!Update.open);
    printf("B finish too early: %s\n", st().c_str());
  }

  printf("\n%d checks, %d failures\n", checks, failures);
  return failures ? 1 : 0;
}
