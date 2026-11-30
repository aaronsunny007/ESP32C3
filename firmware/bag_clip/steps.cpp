#include "steps.h"
#include "config.h"
#include "settings.h"
#include "pet.h"
#include <Preferences.h>
#include <time.h>
#if STEP_SENSOR
#include <Wire.h>
#endif

static Preferences store;
static uint32_t phoneSteps = 0;
static bool havePhoneSteps = false;
static uint32_t ownSteps = 0;
static bool sensorOk = false;
static int32_t day = -1;            // the day the counts belong to
static int32_t goalDay = -2;        // the day the goal was reached

static int32_t todayNum() { return clockValid() ? (int32_t)(time(nullptr) / 86400L) : -1; }

#if STEP_SENSOR
// A tiny MPU6050 reader: wake it up, then read the three acceleration axes.
static bool mpuWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static bool mpuRead(float &g) {     // g = how hard the clip is being shaken, 1.0 = still
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);                 // ACCEL_XOUT_H
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)6) != 6) return false;
  int16_t raw[3];
  for (int i = 0; i < 3; i++) raw[i] = (int16_t)((Wire.read() << 8) | Wire.read());
  float x = raw[0] / 16384.0f, y = raw[1] / 16384.0f, z = raw[2] / 16384.0f;   // +-2 g range
  g = sqrtf(x * x + y * y + z * z);
  return true;
}

// Counts a step when the shake rises above STEP_THRESHOLD after being below it, no more
// often than STEP_MIN_MS. Simple, but it matches a pedometer closely enough for a clip
// hanging off a bag.
static void sensorStep() {
  static unsigned long lastRead = 0, lastStep = 0;
  static bool above = false;
  static float smooth = 1.0f;
  unsigned long now = millis();
  if (now - lastRead < 40) return;             // 25 reads a second is plenty
  lastRead = now;
  float g;
  if (!mpuRead(g)) return;
  smooth = smooth * 0.7f + g * 0.3f;
  if (!above && smooth > STEP_THRESHOLD) {
    above = true;
    if (now - lastStep > STEP_MIN_MS) { ownSteps++; lastStep = now; }
  } else if (above && smooth < STEP_THRESHOLD - 0.06f) {
    above = false;
  }
}
#endif

void stepsBegin() {
  store.begin("steps", false);
  day = store.getInt("day", -1);
  ownSteps = store.getUInt("n", 0);
  goalDay = store.getInt("gday", -2);
#if STEP_SENSOR
  // The OLED has already started Wire on the same pins.
  sensorOk = mpuWrite(0x6B, 0x00) && mpuWrite(0x1C, 0x00);   // wake up, +-2 g
  if (!sensorOk) Serial.println("[steps] no MPU6050 found: using the phone's count");
#endif
}

static void rollOverDay() {
  int32_t t = todayNum();
  if (t < 0 || t == day) return;
  day = t;
  ownSteps = 0;
  phoneSteps = 0;
  store.putInt("day", day);
  store.putUInt("n", 0);
}

void stepsUpdate() {
  rollOverDay();
#if STEP_SENSOR
  if (sensorOk) {
    uint32_t before = ownSteps;
    sensorStep();
    // Save now and then, not on every step: flash has a limited number of writes.
    static unsigned long lastSave = 0;
    if (ownSteps != before && millis() - lastSave > 60000UL) {
      lastSave = millis();
      store.putUInt("n", ownSteps);
    }
  }
#endif
}

void stepsFromPhone(uint32_t n) {
  rollOverDay();
  phoneSteps = n;
  havePhoneSteps = true;
}

bool stepsSensorFitted() { return sensorOk; }

uint32_t stepsToday() { return sensorOk ? ownSteps : phoneSteps; }

bool stepsHaveCount() { return sensorOk || havePhoneSteps; }

bool stepsGoalDoneToday() { return todayNum() >= 0 && goalDay == todayNum(); }

bool stepsGoalJustReached() {
  if (!stepsHaveCount() || settings.stepGoal == 0) return false;
  if (stepsToday() < settings.stepGoal) return false;
  int32_t t = todayNum();
  if (t < 0 || goalDay == t) return false;
  goalDay = t;
  store.putInt("gday", goalDay);
  return true;
}
