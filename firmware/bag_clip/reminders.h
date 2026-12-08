// Reminders set in the Bag Clip app (a date, a time, a short message, how often to repeat and
// whether to beep). The app sends the whole list after every change; the clip keeps it in flash,
// so it works without the phone and survives deep sleep and switching off. When one is due the
// clip beeps (if it has sound on) and shows the message until the pad is tapped. The phone shows
// its own notification at the same time.
// Times are the clock's seconds (the phone's local time, as for the panda); see pet.h.
#pragma once
#include <Arduino.h>

#define REMINDERS_MAX        8     // reminders kept at once
#define REMINDER_TEXT_MAX   24     // characters of text (ASCII; the font has no more)
#define REMINDER_SHOW_MS    60000UL  // the message stays on the screen this long without a tap
#define REMINDER_BEEP_MS     5000UL  // a due reminder with sound on beeps for this long
#define REMINDER_BEEP_GAP_MS 1200UL  // gap between the repeats of that beep
#define REMINDER_REPEAT_MIN_MIN 5    // shortest repeat gap, minutes
#define REMINDER_REPEAT_MAX_MIN 525600 // longest repeat gap, minutes (one year)

struct Reminder {
  uint32_t at;                          // clock seconds when it is due (for a repeating one: the next time)
  uint32_t repeatMin;                   // 0 = once; otherwise it comes back every this many minutes
  uint8_t  sound;                       // 1 = beep when due
  uint8_t  fired;                       // 1 once it has gone off (only ever set for one-off reminders)
  char     text[REMINDER_TEXT_MAX + 1];
};

void remindersBegin();                  // load the list from flash
// Called from the Bluetooth callback. Only copies the text; remindersCheck() applies it.
// Text: one "<clock seconds>|<message>|<repeat minutes, 0 = once>|<sound 1 or 0>" per line.
// The older "<clock seconds>|<message>" lines are read as once, with sound on.
void remindersSet(const char *text);
// Called from the main loop: applies a new list, starts the alert when one is due, and repeats
// the beep for the first few seconds of it.
void remindersCheck();
bool remindersDue();                    // one is due now (used when woken by the timer)
uint32_t remindersNextAt();             // clock seconds of the next one not yet fired, 0 = none
bool remindersAlertActive();
const Reminder &remindersAlert();       // the one showing (valid while remindersAlertActive())
void remindersDismiss();
int remindersUpcomingCount();           // not yet fired, soonest first
const Reminder *remindersUpcomingAt(int i);   // i < remindersUpcomingCount()
