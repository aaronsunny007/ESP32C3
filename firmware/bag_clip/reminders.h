// Reminders set in the Bag Clip app (a date, a time and a short message). The app sends the
// whole list after every change; the clip keeps it in flash, so it works without the phone
// and survives deep sleep and switching off. When one is due the clip beeps and shows the
// message until the pad is tapped. The phone shows its own notification at the same time.
// Times are the clock's seconds (the phone's local time, as for the panda); see pet.h.
#pragma once
#include <Arduino.h>

#define REMINDERS_MAX      8     // reminders kept at once
#define REMINDER_TEXT_MAX 24     // characters of text (ASCII; the font has no more)
#define REMINDER_SHOW_MS  60000UL  // the message stays on the screen this long without a tap

struct Reminder {
  uint32_t at;                          // clock seconds when it is due
  uint8_t  fired;                       // 1 once it has gone off (kept until the app drops it)
  char     text[REMINDER_TEXT_MAX + 1];
};

void remindersBegin();                  // load the list from flash
// Called from the Bluetooth callback. Only copies the text; remindersCheck() applies it.
// Text: one "<clock seconds>|<message>" per line.
void remindersSet(const char *text);
// Called from the main loop: applies a new list, and starts the alert when one is due.
void remindersCheck();
bool remindersDue();                    // one is due now (used when woken by the timer)
uint32_t remindersNextAt();             // clock seconds of the next one not yet fired, 0 = none
bool remindersAlertActive();
const Reminder &remindersAlert();       // the one showing (valid while remindersAlertActive())
void remindersDismiss();
int remindersUpcomingCount();           // not yet fired, soonest first
const Reminder *remindersUpcomingAt(int i);   // i < remindersUpcomingCount()
