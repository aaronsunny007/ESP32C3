#include "reminders.h"
#include "habits.h"
#include "pet.h"
#include "settings.h"
#include <Preferences.h>
#include <time.h>

static Preferences store;
static Reminder slots[REMINDER_SLOTS];

// Which minute each slot last went off, counted from 1970 in minutes. In RTC memory, so
// it survives deep sleep (no flash wear); switching the clip off clears it, and at worst
// one reminder shows twice.
RTC_DATA_ATTR static int32_t firedAt[REMINDER_SLOTS];
RTC_DATA_ATTR static int32_t doneDay[REMINDER_SLOTS];
static const int REMINDER_LATE_MIN = 10;   // still show one up to this late (e.g. after a nap)

static int32_t nowMin()   { return (int32_t)(time(nullptr) / 60L); }
static int32_t todayNum() { return (int32_t)(time(nullptr) / 86400L); }

static int minuteOfDay() {
  int h = clockHour();
  return h < 0 ? -1 : h * 60 + clockMinute();
}

static int weekdayBit() {
  time_t t = time(nullptr);
  struct tm tm;
  gmtime_r(&t, &tm);                        // the clock holds local time (pet.cpp)
  return 1 << tm.tm_wday;                   // tm_wday: 0 = Sunday
}

static void save() { store.putBytes("list", slots, sizeof(slots)); }

void remindersBegin() {
  store.begin("remind", false);
  size_t got = store.getBytes("list", slots, sizeof(slots));
  if (got != sizeof(slots)) {               // first run: a sensible day
    memset(slots, 0, sizeof(slots));
    for (auto &r : slots) r.habit = -1;
    // on, kind, hour, minute, untilHour, everyMin, days (every day), habit, label
    slots[0] = {true,  RK_WATER,   9, 0, 21, 120, 0x7F, 0, "Water"};
    slots[1] = {true,  RK_STRETCH, 10, 0, 19, 60,  0x7F, 2, "Stretch"};
    slots[2] = {true,  RK_BED,     22, 0, 0,  0,   0x7F, -1, "Bedtime"};
    slots[3] = {false, RK_PILL,    9, 0, 0,  0,   0x7F, -1, "Medicine"};
    slots[4] = {false, RK_CLASS,   8, 30, 0, 0,   0x3E, -1, "Class"};   // Mon-Fri
    save();
  }
  for (int i = 0; i < REMINDER_SLOTS; i++)
    if (slots[i].habit >= HABIT_SLOTS) slots[i].habit = -1;
}

bool reminderGet(int slot, Reminder &out) {
  if (slot < 0 || slot >= REMINDER_SLOTS) return false;
  out = slots[slot];
  return true;
}

const char *reminderLabel(int slot) {
  return (slot >= 0 && slot < REMINDER_SLOTS) ? slots[slot].label : "";
}

uint8_t reminderKindOf(int slot) {
  return (slot >= 0 && slot < REMINDER_SLOTS) ? slots[slot].kind : RK_OTHER;
}

// A reminder goes off at its time, and then (if everyMin is set) every so many minutes
// until the end of untilHour. These two work that out with arithmetic, so "every 5
// minutes all day" is no harder than "once at 22:00".
static int slotStart(const Reminder &r) { return r.hour * 60 + r.minute; }

static int slotLast(const Reminder &r) {
  int start = slotStart(r);
  if (r.everyMin == 0) return start;
  int last = r.untilHour * 60 + 59;
  if (last < start) return start;           // untilHour before the start: just the one
  return start + ((last - start) / r.everyMin) * r.everyMin;
}

// The most recent time this slot was due at or before "mod" (-1 = it hasn't yet today).
static int slotDueBy(const Reminder &r, int mod) {
  int start = slotStart(r);
  if (mod < start) return -1;
  if (r.everyMin == 0) return start;
  return min(start + ((mod - start) / r.everyMin) * r.everyMin, slotLast(r));
}

// The next time it is due after "mod" (-1 = not again today).
static int slotNextAfter(const Reminder &r, int mod) {
  int start = slotStart(r);
  if (mod < start) return start;
  if (r.everyMin == 0) return -1;
  int next = start + ((mod - start) / r.everyMin + 1) * r.everyMin;
  return next <= slotLast(r) ? next : -1;
}

int reminderDue() {
  if (!clockValid() || settings.busy) return -1;
  int mod = minuteOfDay();
  if (mod < 0) return -1;
  int day = weekdayBit();
  int32_t now = nowMin();
  int best = -1, bestTime = -1;
  for (int i = 0; i < REMINDER_SLOTS; i++) {
    const Reminder &r = slots[i];
    if (!r.on || !r.label[0] || !(r.days & day)) continue;
    int when = slotDueBy(r, mod);
    if (when < 0 || mod - when > REMINDER_LATE_MIN) continue;
    int32_t at = now - (mod - when);                       // the minute it was due
    if (firedAt[i] >= at) continue;                        // already shown
    if (when > bestTime) { best = i; bestTime = when; }
  }
  return best;
}

void reminderShown(int slot) {
  if (slot < 0 || slot >= REMINDER_SLOTS) return;
  firedAt[slot] = nowMin();
}

void reminderDone(int slot) {
  if (slot < 0 || slot >= REMINDER_SLOTS) return;
  reminderShown(slot);
  doneDay[slot] = clockValid() ? todayNum() : 0;
  if (slots[slot].habit >= 0) habitTick(slots[slot].habit);
}

bool reminderDoneToday(int slot) {
  if (slot < 0 || slot >= REMINDER_SLOTS || !clockValid()) return false;
  return doneDay[slot] == todayNum();
}

uint32_t reminderNextDelaySec() {
  if (!clockValid() || settings.busy) return 0;
  int mod = minuteOfDay();
  if (mod < 0) return 0;
  int day = weekdayBit(), tomorrow = (day << 1) & 0x7F;
  if (tomorrow == 0) tomorrow = 1;                         // Saturday -> Sunday
  long bestIn = -1;
  for (int i = 0; i < REMINDER_SLOTS; i++) {
    const Reminder &r = slots[i];
    if (!r.on || !r.label[0]) continue;
    long in = -1;
    int next = (r.days & day) ? slotNextAfter(r, mod) : -1;
    if (next >= 0) in = next - mod;                        // later today
    else if (r.days & tomorrow) in = (1440 - mod) + slotStart(r);   // first thing tomorrow
    if (in >= 0 && (bestIn < 0 || in < bestIn)) bestIn = in;
  }
  if (bestIn < 0) return 0;
  uint32_t secs = (uint32_t)bestIn * 60UL - (uint32_t)(time(nullptr) % 60L) + 2UL;
  return secs <= REMINDER_WAKE_MAX_S ? secs : 0;
}

int reminderToday(int *out, int max) {
  int day = clockValid() ? weekdayBit() : 0x7F;
  int n = 0;
  // simple insertion sort by time of day
  for (int i = 0; i < REMINDER_SLOTS && n < max; i++) {
    if (!slots[i].label[0] || !(slots[i].days & day)) continue;
    int t = slots[i].hour * 60 + slots[i].minute, k = n;
    while (k > 0 && slots[out[k - 1]].hour * 60 + slots[out[k - 1]].minute > t) { out[k] = out[k - 1]; k--; }
    out[k] = i;
    n++;
  }
  return n;
}

bool remindersApply(const String &payload) {
  bool ok = true;
  int start = 0;
  while (start < (int)payload.length()) {
    int end = payload.indexOf('\n', start);
    if (end < 0) end = payload.length();
    String line = payload.substring(start, end);
    start = end + 1;
    line.trim();
    if (line.isEmpty()) continue;
    int eq = line.indexOf('=');
    if (eq <= 0) { ok = false; continue; }
    int slot = line.substring(0, eq).toInt();
    if (slot < 0 || slot >= REMINDER_SLOTS) { ok = false; continue; }
    // on,kind,hour,minute,untilHour,everyMin,days,habit,label
    String f[9];
    int n = 0, from = eq + 1;
    while (n < 8) {
      int comma = line.indexOf(',', from);
      if (comma < 0) break;
      f[n++] = line.substring(from, comma);
      from = comma + 1;
    }
    f[n++] = line.substring(from);          // the label may contain commas? no: it is last
    if (n < 9) { ok = false; continue; }
    Reminder r;
    r.on        = f[0].toInt() != 0;
    r.kind      = (uint8_t)constrain(f[1].toInt(), 0L, (long)RK_COUNT - 1);
    r.hour      = (uint8_t)constrain(f[2].toInt(), 0L, 23L);
    r.minute    = (uint8_t)constrain(f[3].toInt(), 0L, 59L);
    r.untilHour = (uint8_t)constrain(f[4].toInt(), 0L, 23L);
    r.everyMin  = (uint16_t)constrain(f[5].toInt(), 0L, 720L);
    r.days      = (uint8_t)(f[6].toInt() & 0x7F);
    long hb     = f[7].toInt();
    r.habit     = (hb >= 0 && hb < HABIT_SLOTS) ? (int8_t)hb : -1;
    String label = f[8];
    label.trim();
    strlcpy(r.label, label.c_str(), sizeof(r.label));
    if (r.days == 0) r.days = 0x7F;
    if (r.everyMin && r.everyMin < 5) r.everyMin = 5;
    slots[slot] = r;
    firedAt[slot] = 0;                      // a changed reminder may go off again today
  }
  save();
  return ok;
}

String remindersToString() {
  String s;
  s.reserve(REMINDER_SLOTS * 40);
  for (int i = 0; i < REMINDER_SLOTS; i++) {
    const Reminder &r = slots[i];
    if (!r.label[0]) continue;
    if (s.length()) s += '\n';
    s += String(i) + "=" + String(r.on ? 1 : 0) + "," + String(r.kind) + "," + String(r.hour) + "," +
         String(r.minute) + "," + String(r.untilHour) + "," + String(r.everyMin) + "," +
         String(r.days) + "," + String(r.habit) + "," + r.label;
  }
  return s;
}
