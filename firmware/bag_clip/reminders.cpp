#include "reminders.h"
#include <Preferences.h>
#include <time.h>
#include "config.h"
#include "pet.h"
#include "sound.h"
#include "state.h"

// The list is only changed here, on the main loop: the Bluetooth callback just hands over
// the text (remindersSet), so the flash is never written from two tasks at once.
#define REMINDERS_BUF 320        // enough for REMINDERS_MAX lines (the app's characteristic is this size)
#define MIN_CLOCK_SECS 1600000000UL   // anything earlier is not a real time
#define REMINDER_LATE_S 300UL         // later than this when the list arrives: done, no beep (the phone already showed it)

static Preferences store;
static Reminder list[REMINDERS_MAX];   // soonest first
static uint8_t listCount = 0;
static char incoming[REMINDERS_BUF];
static bool haveIncoming = false;
static bool alertOn = false;
static unsigned long alertSince = 0;
static Reminder alert;

static void save() {
  store.putUChar("n", listCount);
  store.putBytes("list", list, sizeof(list));
}

void remindersBegin() {
  store.begin("reminders", false);
  listCount = store.getUChar("n", 0);
  if (listCount > REMINDERS_MAX) listCount = 0;
  if (listCount) store.getBytes("list", list, sizeof(list));
}

void remindersSet(const char *text) {
  stateLock();
  strlcpy(incoming, text ? text : "", sizeof(incoming));
  haveIncoming = true;
  stateUnlock();
}

static void sortByTime(Reminder *r, int n) {
  for (int i = 1; i < n; i++) {   // insertion sort: at most 8 entries
    Reminder x = r[i];
    int j = i - 1;
    while (j >= 0 && r[j].at > x.at) { r[j + 1] = r[j]; j--; }
    r[j + 1] = x;
  }
}

// Parses the app's text into a new list. An entry that is already fired stays fired while the
// same time and text are still sent, so a re-sent list doesn't make it go off twice.
static void applyText(const char *text) {
  Reminder fresh[REMINDERS_MAX];
  int n = 0;
  const char *p = text;
  while (*p && n < REMINDERS_MAX) {
    const char *eol = strchr(p, '\n');
    size_t len = eol ? (size_t)(eol - p) : strlen(p);
    const char *bar = (const char *)memchr(p, '|', len);
    if (bar && bar > p) {
      uint32_t at = strtoul(p, nullptr, 10);
      if (at >= MIN_CLOCK_SECS) {
        Reminder &r = fresh[n];
        r.at = at;
        r.fired = 0;
        size_t tl = (p + len) - (bar + 1);
        if (tl > REMINDER_TEXT_MAX) tl = REMINDER_TEXT_MAX;
        for (size_t i = 0; i < tl; i++) {
          char ch = bar[1 + i];
          r.text[i] = (ch >= 32 && ch <= 126) ? ch : '?';
        }
        r.text[tl] = 0;
        n++;
      }
    }
    if (!eol) break;
    p = eol + 1;
  }
  for (int i = 0; i < n; i++)
    for (int j = 0; j < listCount; j++)
      if (list[j].fired && list[j].at == fresh[i].at && strcmp(list[j].text, fresh[i].text) == 0)
        fresh[i].fired = 1;
  // Long overdue when the list arrives (the clip was off at the time): count it as done, so it
  // doesn't beep hours late.
  const uint32_t now = clockValid() ? (uint32_t)time(nullptr) : 0;
  for (int i = 0; i < n; i++)
    if (now && fresh[i].at + REMINDER_LATE_S < now) fresh[i].fired = 1;
  sortByTime(fresh, n);
  memcpy(list, fresh, sizeof(fresh[0]) * n);
  listCount = n;
  save();
  Serial.printf("[reminder] list: %d\n", (int)n);
}

static void applyIncoming() {
  static char buf[REMINDERS_BUF];
  bool have = false;
  stateLock();
  if (haveIncoming) {
    memcpy(buf, incoming, sizeof(buf));
    haveIncoming = false;
    have = true;
  }
  stateUnlock();
  if (have) applyText(buf);
}

void remindersCheck() {
  applyIncoming();
  if (alertOn && millis() - alertSince > REMINDER_SHOW_MS) alertOn = false;
  if (alertOn || !clockValid()) return;
  uint32_t now = (uint32_t)time(nullptr);
  for (int i = 0; i < listCount; i++) {
    if (!list[i].fired && list[i].at <= now) {
      list[i].fired = 1;
      alert = list[i];
      alertOn = true;
      alertSince = millis();
      save();
      soundPlay(SND_REMINDER);   // respects Menu -> Sound Off
      Serial.printf("[reminder] due: %s\n", alert.text);
      return;   // the next one (if any) waits until this one is dismissed
    }
  }
}

bool remindersDue() {
  if (!clockValid()) return false;
  uint32_t now = (uint32_t)time(nullptr);
  for (int i = 0; i < listCount; i++)
    if (!list[i].fired && list[i].at <= now) return true;
  return false;
}

uint32_t remindersNextAt() {
  for (int i = 0; i < listCount; i++)
    if (!list[i].fired) return list[i].at;   // sorted, so the first one is the soonest
  return 0;
}

bool remindersAlertActive() { return alertOn; }
const Reminder &remindersAlert() { return alert; }
void remindersDismiss() { alertOn = false; }

int remindersUpcomingCount() {
  int n = 0;
  for (int i = 0; i < listCount; i++) if (!list[i].fired) n++;
  return n;
}

const Reminder *remindersUpcomingAt(int i) {
  for (int j = 0; j < listCount; j++) {
    if (list[j].fired) continue;
    if (i-- == 0) return &list[j];
  }
  return nullptr;
}
