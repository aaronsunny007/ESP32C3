#include "habits.h"
#include "pet.h"
#include <Preferences.h>
#include <time.h>

static Preferences store;
static Habit habits[HABIT_SLOTS];

static int32_t todayNum() { return (int32_t)(time(nullptr) / 86400L); }

static void save() {
  store.putBytes("list", habits, sizeof(habits));
}

void habitsBegin() {
  store.begin("habits", false);
  size_t got = store.getBytes("list", habits, sizeof(habits));
  if (got != sizeof(habits)) {           // first run: three to start with
    memset(habits, 0, sizeof(habits));
    static const char *const START[] = {"Water", "Read", "Stretch"};
    for (int i = 0; i < 3; i++) strlcpy(habits[i].label, START[i], sizeof(habits[i].label));
    for (auto &h : habits) h.lastDay = -1;
    save();
  }
}

int habitCount() {
  int n = 0;
  for (auto &h : habits) if (h.label[0]) n++;
  return n;
}

bool habitGet(int i, Habit &out) {
  if (i < 0 || i >= HABIT_SLOTS || !habits[i].label[0]) return false;
  out = habits[i];
  // A missed day breaks the streak, so show 0 until it is ticked again.
  if (clockValid() && out.lastDay >= 0 && out.lastDay < todayNum() - 1) out.streak = 0;
  return true;
}

bool habitDoneToday(int i) {
  if (i < 0 || i >= HABIT_SLOTS || !habits[i].label[0] || !clockValid()) return false;
  return habits[i].lastDay == todayNum();
}

bool habitTick(int i) {
  if (i < 0 || i >= HABIT_SLOTS || !habits[i].label[0] || !clockValid()) return false;
  int32_t d = todayNum();
  if (habits[i].lastDay == d) return false;          // already done today
  habits[i].streak = (habits[i].lastDay == d - 1) ? habits[i].streak + 1 : 1;
  habits[i].best = max(habits[i].best, habits[i].streak);
  habits[i].lastDay = d;
  save();
  return true;
}

bool habitTickByLabel(const char *label) {
  for (int i = 0; i < HABIT_SLOTS; i++)
    if (habits[i].label[0] && strcasecmp(habits[i].label, label) == 0) return habitTick(i);
  return false;
}

uint16_t habitBestStreak() {
  uint16_t best = 0;
  for (int i = 0; i < HABIT_SLOTS; i++) {
    Habit h;
    if (habitGet(i, h)) best = max(best, h.streak);
  }
  return best;
}

bool habitsApply(const String &payload) {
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
    String label = line.substring(eq + 1);
    label.trim();
    if (slot < 0 || slot >= HABIT_SLOTS || (int)label.length() > (int)sizeof(habits[0].label) - 1) { ok = false; continue; }
    if (label.isEmpty()) {
      memset(&habits[slot], 0, sizeof(Habit));
      habits[slot].lastDay = -1;
    } else if (strcmp(habits[slot].label, label.c_str()) != 0) {
      strlcpy(habits[slot].label, label.c_str(), sizeof(habits[slot].label));
      habits[slot].streak = 0;                        // a renamed habit starts again
      habits[slot].lastDay = -1;
    }
  }
  save();
  return ok;
}

String habitsToString() {
  String s;
  s.reserve(HABIT_SLOTS * 24);
  for (int i = 0; i < HABIT_SLOTS; i++) {
    Habit h;
    if (!habitGet(i, h)) continue;
    if (s.length()) s += '\n';
    s += String(i) + "=" + h.label + "," + String(h.streak) + "," + String(h.best) +
         "," + String(habitDoneToday(i) ? 1 : 0);
  }
  return s;
}
