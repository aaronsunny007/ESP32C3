#include "pet.h"
#include "config.h"
#include "outfit_ids.h"
#include "habits.h"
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

// Hat by season and slot of the day. Two rows per season: the second is worn every other week.
// Slots: morning, day, lunch, afternoon, evening (hours in config.h). Three hats: a sprout,
// a cowboy hat and a party hat. Change one by naming another OUTFIT_ constant from outfit_ids.h.
enum Season : uint8_t { SPRING, SUMMER, AUTUMN, WINTER };
static const uint8_t HATS[4][2][5] = {
  /* spring */ {{OUTFIT_SPROUT, OUTFIT_SPROUT, OUTFIT_COWBOY, OUTFIT_COWBOY, OUTFIT_PARTY},
                {OUTFIT_SPROUT, OUTFIT_COWBOY, OUTFIT_COWBOY, OUTFIT_SPROUT, OUTFIT_PARTY}},
  /* summer */ {{OUTFIT_COWBOY, OUTFIT_COWBOY, OUTFIT_COWBOY, OUTFIT_COWBOY, OUTFIT_PARTY},
                {OUTFIT_COWBOY, OUTFIT_COWBOY, OUTFIT_SPROUT, OUTFIT_COWBOY, OUTFIT_COWBOY}},
  /* autumn */ {{OUTFIT_SPROUT, OUTFIT_COWBOY, OUTFIT_COWBOY, OUTFIT_COWBOY, OUTFIT_PARTY},
                {OUTFIT_COWBOY, OUTFIT_COWBOY, OUTFIT_COWBOY, OUTFIT_PARTY,  OUTFIT_PARTY}},
  /* winter */ {{OUTFIT_COWBOY, OUTFIT_COWBOY, OUTFIT_COWBOY, OUTFIT_PARTY,  OUTFIT_PARTY},
                {OUTFIT_COWBOY, OUTFIT_COWBOY, OUTFIT_SPROUT, OUTFIT_COWBOY, OUTFIT_PARTY}},
};

static Season seasonNow(const struct tm &t) {
  static const Season BY_MONTH[12] = {WINTER, WINTER, SPRING, SPRING, SPRING, SUMMER,
                                      SUMMER, SUMMER, AUTUMN, AUTUMN, AUTUMN, WINTER};
  Season s = BY_MONTH[t.tm_mon];
  return SOUTHERN_HEMISPHERE ? (Season)((s + 2) % 4) : s;
}

uint8_t hatNow() {
  struct tm t;
  if (!now(t)) return 0;                                                  // no clock yet
  int h = t.tm_hour;
  if (between(h, NIGHT_FROM_HOUR, NIGHT_TO_HOUR)) return 0;               // asleep in its cap
  static const int FROM[5] = {OUTFIT_MORNING_HOUR, OUTFIT_DAY_HOUR, OUTFIT_LUNCH_HOUR,
                              OUTFIT_AFTERNOON_HOUR, OUTFIT_EVENING_HOUR};
  int slot = -1;
  for (int i = 0; i < 5; i++) if (h >= FROM[i]) slot = i;                 // the latest slot that has started
  if (slot < 0) return 0;                                                 // before the first slot
  int week = (int)((time(nullptr) / 86400L + 3) / 7);                     // weeks start on Monday (1 Jan 1970 was a Thursday)
  return HATS[seasonNow(t)][week & 1][slot];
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

// ---------- outfits ----------
// The longest streak you have going: feeding the panda, or any of the habits.
static const uint16_t OUTFIT_DAYS[OUTFIT_COUNT] = {0, 3, 7, 14, 30};
static const char *const OUTFIT_NAMES[OUTFIT_COUNT] = {"nothing yet", "bow tie", "cap", "scarf", "crown"};

uint16_t outfitStreak() { return max(petStreak(), habitBestStreak()); }

Outfit outfitNow() {
  uint16_t days = outfitStreak();
  Outfit o = OUTFIT_NONE;
  for (uint8_t i = 1; i < OUTFIT_COUNT; i++) if (days >= OUTFIT_DAYS[i]) o = (Outfit)i;
  return o;
}

uint16_t outfitDaysFor(Outfit o) { return o < OUTFIT_COUNT ? OUTFIT_DAYS[o] : 0; }
const char *outfitName(Outfit o) { return o < OUTFIT_COUNT ? OUTFIT_NAMES[o] : ""; }
