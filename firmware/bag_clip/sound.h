// The piezo buzzer on BUZZER_PIN: short tunes and beeps. A small background task plays
// them, so a tune never holds up the screen or the touch pad. A new sound replaces the
// one playing. Menu -> Sound (or the app) sets Off / Low / High; only "Ring my clip"
// ignores Off, because you're looking for the clip.
// Wiring: GPIO10 -> 100 ohm resistor -> piezo -> GND. It must be a PASSIVE piezo (a bare
// piezo disc or a "passive buzzer"): an active buzzer only ever makes one tone.
#pragma once
#include <Arduino.h>

enum Sound : uint8_t {
  SND_SILENCE,     // stops whatever is playing
  SND_TAP,         // a tap: play / pause, a menu move
  SND_NEXT,        // two taps: next song
  SND_PREV,        // three taps: previous song
  SND_OPEN,        // hold: menu opens, or an item is chosen
  SND_BACK,        // hold inside an item: back to the list
  SND_BIRTHDAY,    // the greeting at switch-on: Happy Birthday
  SND_HAT_POP,     // the paw takes the cap off
  SND_FROM,        // "From your lovely panda"
  SND_JUMP,        // Panda run
  SND_SNACK,
  SND_MILESTONE,   // every 100 points
  SND_GAME_OVER,
  SND_NEW_BEST,
  SND_FEED,        // Feed panda: nom nom ... yum
  SND_FULL,        // already fed today
  SND_HUNGRY,      // the panda is hungry
  SND_GIGGLE,      // petted
  SND_BATT_WARN,   // battery getting low
  SND_BATT_LOW,    // battery flat: going to sleep
  SND_POWER_OFF,
  SND_PREVIEW,     // Sound menu: how loud the new level is
  SND_RING,        // Ring my clip
  SND_REMINDER,    // a reminder is due (water, medicine, stretch, bedtime)
  SND_BEDTIME,     // the bedtime reminder: softer and slower
  SND_DONE,        // "done" ticked off a reminder or a habit
  SND_NOTE_IN,     // a note from the family arrived
  SND_HELLO,       // another clip came past
  SND_GOAL,        // the step goal is reached: the panda dances
  SND_LEAVE,       // "You forgot your bag!": the phone has walked off
  SND_SOS,         // SOS counting down / going out
  SND_FIND_PHONE,  // ringing your phone
  SND_BREATHE_IN,  // breathing exercise: breathe in
  SND_BREATHE_OUT,
  SND_COUNT
};

void soundBegin();
void soundPlay(Sound s);        // nothing when the sound is set to Off, or during silent hours
// For alerts: plays the sound, or returns false during silent hours (or with the sound
// off) so the caller can flash the screen instead (uiFlash()).
bool soundAlert(Sound s);
bool soundQuietNow();           // inside the silent hours set in the app
void soundPreview(uint8_t level);   // plays SND_PREVIEW at this level (0 = silence)
void soundRing(unsigned long ms);   // Ring my clip: loud, repeats for ms (even when Off)
void soundRingStop();
bool soundRinging();
void soundStop();               // before deep sleep
