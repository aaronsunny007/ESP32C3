// Reminders: water, medicine, class, stretch, bedtime. Each slot is a time of day (and
// optionally "then every N minutes until hour X"), the days it runs on, and the habit it
// ticks off when you tap "done". The clip keeps them in flash and even wakes itself from
// sleep for one (bag_clip.ino). Edit them in the Bag Clip app; the clip only shows them.
#pragma once
#include <Arduino.h>
#include "config.h"

enum ReminderKind : uint8_t { RK_WATER, RK_PILL, RK_CLASS, RK_STRETCH, RK_BED, RK_OTHER, RK_COUNT };

struct Reminder {
  bool     on;
  uint8_t  kind;        // ReminderKind: picks the little picture
  uint8_t  hour, minute;// the first time of day
  uint8_t  untilHour;   // repeats stop after this hour (only used when everyMin > 0)
  uint16_t everyMin;    // 0 = once a day, else repeat this often
  uint8_t  days;        // bit 0 = Sunday ... bit 6 = Saturday (0x7F = every day)
  int8_t   habit;       // habit index to tick when done, -1 = none
  char     label[17];
};

void remindersBegin();
bool reminderGet(int slot, Reminder &out);
// "0=1,0,9,0,21,120,127,0,Water" (slot = on,kind,hour,minute,untilHour,everyMin,days,habit,label)
// one per line; a line with on=0 switches that slot off. Returns false if anything was rejected.
bool remindersApply(const String &payload);
String remindersToString();

// The reminder that is due now (-1 = none). Call it once a second; it only reports each
// one once. reminderShown() tells it the screen is up.
int  reminderDue();
void reminderShown(int slot);
void reminderDone(int slot);     // tapped "done": ticks its habit too
const char *reminderLabel(int slot);
uint8_t reminderKindOf(int slot);
// How many seconds until the next reminder (0 = none within REMINDER_WAKE_MAX_S): the
// clip sets a sleep timer for it.
uint32_t reminderNextDelaySec();
// Today's list for the Reminders screen: slots that run today, in time order.
int  reminderToday(int *slots, int max);
bool reminderDoneToday(int slot);
