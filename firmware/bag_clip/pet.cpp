#include "pet.h"
#include "config.h"
#include <Preferences.h>
#include <sys/time.h>
#include <time.h>

static Preferences store;
static int32_t fedDay = -1;        // day number (days since 1970) of the last feeding
static uint16_t streak = 0;
static unsigned long patAt = 0;

// The clock holds the phone's local time as if it were UTC, so no time zone maths here.
void clockSet(uint32_t localSecs) {
  if (localSecs < 1600000000UL) return;   // nonsense
  struct timeval tv = {(time_t)localSecs, 0};
  settimeofday(&tv, nullptr);
}

bool clockValid() { return time(nullptr) > 1600000000L; }

static bool now(struct tm &t) {
  if (!clockValid()) return false;
  time_t s = time(nullptr);
  gmtime_r(&s, &t);
  return true;
}

int clockHour()   { struct tm t; return now(t) ? t.tm_hour : -1; }
int clockMinute() { struct tm t; return now(t) ? t.tm_min : -1; }

static int32_t today() { return (int32_t)(time(nullptr) / 86400L); }

static bool between(int h, int from, int to) {   // to is exclusive; wraps past midnight
  return from <= to ? (h >= from && h < to) : (h >= from || h < to);
}

Mood moodNow() {
  int h = clockHour();
  if (h < 0) return MOOD_NORMAL;
  if (between(h, NIGHT_FROM_HOUR, NIGHT_TO_HOUR)) return MOOD_NIGHT;
  if (between(h, MORNING_FROM_HOUR, MORNING_TO_HOUR)) return MOOD_MORNING;
  if (between(h, LUNCH_FROM_HOUR, LUNCH_TO_HOUR)) return MOOD_LUNCH;
  return MOOD_NORMAL;
}

uint8_t outfitNow() {
  int h = clockHour();
  if (h < 0 || between(h, NIGHT_FROM_HOUR, NIGHT_TO_HOUR)) return 0;   // no clock, or asleep in its cap
  static const int FROM[] = {OUTFIT_SPROUT_HOUR, OUTFIT_CAP_HOUR, OUTFIT_CHEF_HOUR, OUTFIT_SUN_HOUR, OUTFIT_PARTY_HOUR};
  uint8_t worn = 0;
  for (uint8_t i = 0; i < sizeof(FROM) / sizeof(FROM[0]); i++)
    if (h >= FROM[i]) worn = i + 1;        // the latest hat whose hour has come
  return worn;
}

void petBegin() {
  store.begin("panda", false);
  fedDay = store.getInt("fedDay", -1);
  streak = store.getUShort("streak", 0);
}

FeedResult petFeed() {
  if (!clockValid()) return FEED_NO_CLOCK;
  int32_t d = today();
  if (d == fedDay) return FEED_FULL;
  streak = (fedDay == d - 1) ? streak + 1 : 1;
  fedDay = d;
  store.putInt("fedDay", fedDay);
  store.putUShort("streak", streak);
  return FEED_YUM;
}

bool petHungry() {
  if (!PET_HUNGER_ENABLED || !clockValid()) return false;
  return fedDay != today() && clockHour() >= HUNGRY_FROM_HOUR && !between(clockHour(), NIGHT_FROM_HOUR, NIGHT_TO_HOUR);
}

uint16_t petStreak() {
  // a missed day breaks the streak (it shows 0 until the next feeding)
  if (clockValid() && fedDay < today() - 1) return 0;
  return streak;
}

void petPat() { patAt = millis() | 1; }
unsigned long petPatAt() { return patAt; }
