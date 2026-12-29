// Everything drawn on the 128x64 OLED (1.3" SH1106).
#pragma once
#include <Arduino.h>
#include "state.h"
#include "dino.h"

enum Screen : uint8_t {
  SCR_NOW_PLAYING,
  SCR_PANDA,         // idle: nothing playing
  SCR_SETUP,         // not paired yet: pair a phone
  SCR_PASSKEY,       // Bluetooth pairing PIN
  SCR_INFO,          // long press: battery, version
};

// Starts the screen. Never waits: the panel needs a moment after power-on, so what is drawn
// before that is kept and shown by uiUpdate(), which the main loop calls on every pass.
void uiBegin();
void uiUpdate();
bool uiAnimating();                // the last frame left something still gliding: draw again soon
void uiSetContrast(uint8_t contrast);
void uiOff();                      // screen off (it comes back on with the next picture drawn)
void uiGreeting(uint8_t stage);
// The paw takes the cap off: start it, then call uiGreetingHatOff() until it returns false.
void uiGreetingHatOffStart();
bool uiGreetingHatOff();
void uiMessage(const char *line1, const char *line2 = nullptr, const char *line3 = nullptr);
// Idle panda: true freezes the animation on its resting picture (screen dimmed),
// false restarts it from the beginning.
void uiPandaRest(bool rest);
// The menu's screens (menu.cpp decides when): each clears and draws the whole screen.
void uiMenuList(const char *const *labels, int count, int selected);
void uiMusic(const AppState &st);
void uiDino(const DinoGame &g);
void uiMotivation(const char *text, int number, int count);
// Feed panda: result is a FeedResult (pet.h), ms = how long since it was fed.
void uiFeed(int result, int streak, unsigned long ms);
// Brightness and Sound: a row of choices, the selected one filled in.
void uiChoice(const char *title, const char *const *names, int count, int selected);
// Ring my clip: "Here I am!" until the pad is tapped.
void uiRing(unsigned long ms);
// A reminder from the app is due (text, and its clock time), until the pad is tapped.
void uiReminder(const char *text, uint32_t at);
// Menu -> Reminders: one upcoming reminder (text = nullptr: none), index of total.
void uiReminderEntry(const char *text, uint32_t at, int index, int total);
// Draws the screen if a new frame is due (frame rate is capped inside).
void uiRender(Screen screen, const AppState &st, bool force = false);
