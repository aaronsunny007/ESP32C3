// Host-side tests for the firmware's pure logic: settings validation and the battery
// maths. These are the paths a bench test cannot reach -- a rejected setting looks the
// same as an accepted one on the screen, and a wrong battery curve only shows up as a
// clip that sleeps with charge left.
//
//   g++ -std=c++17 -I tests/host -I firmware/bag_clip -DBATT_FITTED=1 (one line)
//       tests/host/test_logic.cpp firmware/bag_clip/battery.cpp
//       firmware/bag_clip/settings.cpp -o /tmp/t && /tmp/t
#include "arduino_stub.h"
#include "config.h"
#include "settings.h"
#include "battery.h"

unsigned long g_millis = 1000;
int g_adc_mv = 2000;

static int failures = 0;
#define CHECK(cond)                                                              \
  do {                                                                           \
    if (cond) { printf("  ok   %s\n", #cond); }                                  \
    else { printf("  FAIL %s   (%s:%d)\n", #cond, __FILE__, __LINE__); failures++; } \
  } while (0)

// Sets the fake ADC so the divider maths yields `mv` as the battery voltage.
static void setBatteryMv(int mv) { g_adc_mv = (int)(mv / (BATT_DIVIDER * BATT_CAL)); }

int main() {
  printf("settings validation\n");
  settingsBegin();
  // Defaults load when NVS is empty.
  CHECK(settings.brightness == DEFAULT_BRIGHTNESS);
  CHECK(settings.sleepAfterMin == DEFAULT_SLEEP_MIN);

  // Out-of-range values are refused and change nothing.
  uint8_t before = settings.brightness;
  CHECK(settingsApply("brightness=0") == false);       // 1-255, so 0 is invalid
  CHECK(settings.brightness == before);
  CHECK(settingsApply("brightness=256") == false);
  CHECK(settingsApply("sleep=999") == false);          // 0-240
  CHECK(settingsApply("scroll=0") == false);           // 1-5
  CHECK(settingsApply("sound=3") == false);            // 0-2
  CHECK(settingsApply("dim=4000") == false);           // 0-3600

  // Non-numeric values must not read as 0 -- "sleep=never" would mean "never sleep".
  CHECK(settingsApply("sleep=never") == false);
  CHECK(settingsApply("sleep=") == false);
  CHECK(settingsApply("sleep=-1") == false);
  CHECK(settingsApply("nonsense=1") == false);

  // Valid values apply, including several at once.
  CHECK(settingsApply("art=0;sound=1") == true);
  CHECK(settings.showArt == false);
  CHECK(settings.sound == 1);
  CHECK(settingsApply("brightness=120;dim=10;sleep=2;scroll=5;art=1") == true);
  CHECK(settings.brightness == 120);
  CHECK(settings.dimAfterSec == 10);
  CHECK(settings.sleepAfterMin == 2);
  CHECK(settings.scrollSpeed == 5);
  CHECK(settings.showArt == true);

  // One bad pair rejects the whole line, so a half-applied line can't happen.
  CHECK(settingsApply("brightness=200;sleep=999") == false);
  CHECK(settings.brightness == 120);

  // What the app and the clip read back must round-trip.
  // 3.3.0 added the quiet hours, forgot-bag, clip hello, SOS, busy, step goal and name
  // fields; the rest of this line is still at its defaults.
  CHECK(settingsToString() == String("brightness=120;dim=10;sleep=2;scroll=5;art=1;sound=1;"
                                     "quiet=1;qfrom=22;qto=7;leave=1;peers=0;sos=1;busy=0;"
                                     "goal=6000;name=BagClip"));

  printf("battery curve\n");
  setBatteryMv(4200); batteryBegin();
  CHECK(batteryMv() > 4150 && batteryMv() < 4250);
  CHECK(batteryPercent() == 100);
  setBatteryMv(3750); batteryBegin();
  CHECK(batteryPercent() == 30);
  setBatteryMv(3500); batteryBegin();
  CHECK(batteryPercent() == 0);
  setBatteryMv(3300); batteryBegin();
  CHECK(batteryPercent() == 0);                        // below the curve, never negative
  CHECK(batteryPresent() == true);

  printf("boot battery check needs three readings to agree\n");
  setBatteryMv(3400); batteryBegin();
  CHECK(batteryConfirmCritical() == true);             // genuinely flat
  setBatteryMv(3800); batteryBegin();
  CHECK(batteryConfirmCritical() == false);            // healthy
  setBatteryMv(4600); batteryBegin();
  CHECK(batteryConfirmCritical() == false);            // on USB, not flat
  setBatteryMv(500);  batteryBegin();
  CHECK(batteryConfirmCritical() == false);            // no divider fitted
  CHECK(batteryPresent() == false);

  printf("%s\n", failures ? "FAILED" : "all passed");
  return failures ? 1 : 0;
}
