// Everything drawn on the 128x64 SSD1306.
#pragma once
#include <Arduino.h>
#include "state.h"
#include "dino.h"
#include "stack.h"
#include "pet.h"

enum Screen : uint8_t {
  SCR_NOW_PLAYING,
  SCR_PANDA,         // idle: nothing playing
  SCR_SETUP,         // no Wi-Fi saved: pair a phone
  SCR_PASSKEY,       // Bluetooth pairing PIN
  SCR_INFO,          // long press: IP, battery, version
};

bool uiBegin();
void uiSetContrast(uint8_t contrast);
unsigned long uiDrawCount();   // frames pushed to the OLED since boot (duty report)
void uiOff();                      // screen off (it comes back on with the next picture drawn)
void uiGreeting(uint8_t stage);
void uiGreetingHatOff();
void uiMessage(const char *line1, const char *line2 = nullptr, const char *line3 = nullptr);
// Idle panda: true freezes the animation on its resting picture (screen dimmed),
// false restarts it from the beginning.
void uiPandaRest(bool rest);
// The menu's screens (menu.cpp decides when): each clears and draws the whole screen.
void uiMenuList(const char *const *labels, int count, int selected, const char *title = "Menu");
void uiMusic(const AppState &st);
void uiDino(const DinoGame &g);
void uiMotivation(const char *text, int number, int count);
// Feed panda: result is a FeedResult (pet.h), ms = how long since it was fed.
void uiFeed(int result, int streak, unsigned long ms);
// Brightness and Sound: a row of choices, the selected one filled in.
void uiChoice(const char *title, const char *const *names, int count, int selected);
// Ring my clip: "Here I am!" until the pad is tapped.
void uiRing(unsigned long ms);
// Bamboo stack (the second game).
void uiStack(const StackGame &g);
// Brightness / Sound / on-off settings with a line of small print under the choices.
void uiChoiceHint(const char *title, const char *const *names, int count, int selected, const char *hint);

// ---------- screens the main loop drives over everything else (like uiRing) ----------
// Which one is up (bag_clip.ino keeps track; it lives here so the sketch's generated
// function prototypes can see it).
enum Alert : uint8_t {
  AL_NONE,
  AL_FIND_PHONE,    // ringing your phone
  AL_SOS,           // the SOS countdown and what came of it
  AL_LEAVE,         // "You forgot your bag!"
  AL_NIGHT_LIGHT,   // a white screen
  AL_REMINDER,      // water, medicine, stretch, bedtime
  AL_NOTE,          // a note from the family
  AL_HELLO,         // another clip came past
  AL_GOAL,          // the step goal is reached
};

// The hold meter: how long the pad has been held, and what letting go will do now
// (1.5 s the menu, 3 s ring my phone, 5 s SOS).
void uiHold(unsigned long heldMs);
void uiFindPhone(unsigned long ms, bool linked);
// stage: 0 = counting down (secsLeft), 1 = sent, 2 = the phone didn't answer, 3 = called off
void uiSos(int secsLeft, int stage);
void uiLeaveAlert(unsigned long ms);          // "You forgot your bag!"
void uiNightLight(unsigned long ms);          // a white screen to find things by
void uiReminder(const char *label, uint8_t kind, unsigned long ms, bool done);
void uiNote(const char *from, const char *text, bool heart, unsigned long ms);
void uiHello(const char *name, unsigned long ms);   // another clip came past
void uiCelebrate(uint32_t steps, unsigned long ms); // the step goal: the panda dances
// Silent hours: instead of beeping, blink the screen so you notice it.
void uiFlash();

// ---------- menu screens (menu.cpp says when to draw them) ----------
void uiClock(const AppState &st);
void uiSteps(uint32_t steps, uint16_t goal, bool haveCount, bool onClip);
void uiWeather(const AppState &st);
void uiRemindersList(const int *slots, int count, int selected);
void uiHabitsList(int selected, bool justTicked);
void uiBreathe(uint8_t phase, unsigned long inPhase, unsigned long phaseLen, int cycles);
void uiCard(int index, int count, bool showAnswer);
void uiNotesList(int index);
void uiBusy(bool on);
void uiOutfits();
// Draws the screen if a new frame is due (frame rate is capped inside).
void uiRender(Screen screen, const AppState &st, bool force = false);
