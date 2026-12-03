// Draws every screen of the clip on a PC and writes it out as a picture, so the layout
// can be checked without the hardware. See README.md in this folder.
//
// Only ui.cpp is the real thing (plus Adafruit-GFX); everything it asks about - the
// battery, the clock, the reminders, the habits - is faked here with made-up answers.
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <cstdio>
#include <ctime>
#include <vector>
#include <string>
#include "../../firmware/bag_clip/ui.h"
#include "../../firmware/bag_clip/settings.h"
#include "../../firmware/bag_clip/reminders.h"
#include "../../firmware/bag_clip/habits.h"
#include "../../firmware/bag_clip/cards.h"
#include "../../firmware/bag_clip/outfit_ids.h"
#include "../../firmware/bag_clip/notes.h"
#include "../../firmware/bag_clip/steps.h"
#include "../../firmware/bag_clip/sound.h"
#include "../../firmware/bag_clip/pet.h"
#include "../../firmware/bag_clip/battery.h"
#include "../../firmware/bag_clip/dino.h"
#include "../../firmware/bag_clip/stack.h"

FakeSerial Serial;
FakeWire Wire;
Settings settings;

// ---------- the clock the fake world runs on ----------
static unsigned long fakeMillis = 0;
unsigned long millis() { return fakeMillis; }

// ---------- what ui.cpp asks about ----------
static int fakeHour = 15, fakeMinute = 42;
static uint16_t fakeStreak = 8;          // long enough for the cap
static uint32_t fakeSteps = 6410;
static bool fakeStepsKnown = true;
static int fakeNoteCount = 2;

void batteryBegin() {}
void batteryUpdate() {}
int  batteryPercent() { return 72; }
int  batteryMv() { return 3920; }
bool batteryPresent() { return true; }
bool batteryOnUsb() { return false; }
bool batteryCritical() { return false; }

void clockSet(uint32_t) {}
bool clockValid() { return true; }
int  clockHour() { return fakeHour; }
int  clockMinute() { return fakeMinute; }
Mood moodNow() { return MOOD_NORMAL; }
void petBegin() {}
FeedResult petFeed() { return FEED_YUM; }
bool petHungry() { return false; }
uint16_t petStreak() { return fakeStreak; }
void petPat() {}
unsigned long petPatAt() { return 0; }
// The seasonal hat (hatNow) is separate from the earned outfit (outfitNow): the preview
// shows the cowboy hat, which is what most of the week lands on.
uint8_t hatNow() { return OUTFIT_COWBOY; }
static const uint16_t OUTFIT_DAYS_[] = {0, 3, 7, 14, 30};
static const char *const OUTFIT_NAMES_[] = {"nothing yet", "bow tie", "cap", "scarf", "crown"};
uint16_t outfitStreak() { return fakeStreak; }
Outfit outfitNow() {
  Outfit o = OUTFIT_NONE;
  for (uint8_t i = 1; i < OUTFIT_COUNT; i++) if (fakeStreak >= OUTFIT_DAYS_[i]) o = (Outfit)i;
  return o;
}
uint16_t outfitDaysFor(Outfit o) { return OUTFIT_DAYS_[o]; }
const char *outfitName(Outfit o) { return OUTFIT_NAMES_[o]; }

void soundBegin() {}
void soundPlay(Sound) {}
bool soundAlert(Sound) { return true; }
bool soundQuietNow() { return false; }
void soundPreview(uint8_t) {}
void soundRing(unsigned long) {}
void soundRingStop() {}
bool soundRinging() { return false; }
void soundStop() {}

// reminders: two in the list, the first one already done
static Reminder fakeReminders[REMINDER_SLOTS];
void remindersBegin() {}
bool reminderGet(int slot, Reminder &out) {
  if (slot < 0 || slot >= REMINDER_SLOTS) return false;
  out = fakeReminders[slot];
  return out.label[0] != 0;
}
bool remindersApply(const String &) { return true; }
String remindersToString() { return String(""); }
int reminderDue() { return -1; }
void reminderShown(int) {}
void reminderDone(int) {}
const char *reminderLabel(int slot) { return fakeReminders[slot].label; }
uint8_t reminderKindOf(int slot) { return fakeReminders[slot].kind; }
uint32_t reminderNextDelaySec() { return 0; }
int reminderToday(int *slots, int max) {
  int n = 0;
  for (int i = 0; i < REMINDER_SLOTS && n < max; i++) if (fakeReminders[i].label[0]) slots[n++] = i;
  return n;
}
bool reminderDoneToday(int slot) { return slot == 0; }

static Habit fakeHabits[HABIT_SLOTS];
void habitsBegin() {}
int  habitCount() { return 3; }
bool habitGet(int i, Habit &out) {
  if (i < 0 || i >= HABIT_SLOTS || !fakeHabits[i].label[0]) return false;
  out = fakeHabits[i];
  return true;
}
bool habitDoneToday(int i) { return i == 0; }
bool habitTick(int) { return true; }
bool habitTickByLabel(const char *) { return true; }
uint16_t habitBestStreak() { return fakeStreak; }
bool habitsApply(const String &) { return true; }
String habitsToString() { return String(""); }

void cardsBegin() {}
int cardCount() { return 7; }
const char *cardQuestion(int) { return "What is the capital of France?"; }
const char *cardAnswer(int) { return "Paris"; }
bool cardsApply(const String &) { return true; }
bool cardsAppend(const String &) { return true; }
int cardsShuffleNext(int c) { return c + 1; }

void notesBegin() {}
int  noteCount() { return fakeNoteCount; }
bool noteGet(int i, Note &out) {
  if (i >= fakeNoteCount) return false;
  memset(&out, 0, sizeof(out));
  strlcpy(out.from, "Mum", sizeof(out.from));
  strlcpy(out.text, "Have a lovely day at school!", sizeof(out.text));
  out.heart = true;
  return true;
}
bool noteAdd(const String &) { return true; }
void notesMarkRead() {}
int  notesUnread() { return fakeNoteCount; }
uint32_t notesVersion() { return 1; }

void stepsBegin() {}
void stepsUpdate() {}
void stepsFromPhone(uint32_t) {}
uint32_t stepsToday() { return fakeSteps; }
bool stepsHaveCount() { return fakeStepsKnown; }
bool stepsSensorFitted() { return false; }
bool stepsGoalJustReached() { return false; }
bool stepsGoalDoneToday() { return fakeSteps >= settings.stepGoal; }

void settingsBegin() {}
void settingsSave() {}
bool settingsApply(const String &) { return true; }
String settingsToString() { return String(""); }

uint32_t dinoHighScore = 420;
uint16_t stackHighScore = 23;
void dinoReset(DinoGame &) {}
void dinoJump(DinoGame &) {}
void dinoUpdate(DinoGame &, uint32_t) {}
void stackReset(StackGame &) {}
void stackTap(StackGame &) {}
void stackUpdate(StackGame &, uint32_t) {}

// the shared state, enough for drawing
static AppState state;
void stateBegin() {}
void stateLock() {}
void stateUnlock() {}
AppState stateGet() { return state; }
AppState &stateRef() { return state; }
void stateToast(const char *) {}
void toDisplayable(const char *in, char *out, size_t len) { strlcpy(out, in, len); }
void sendCommand(Command) {}
bool receiveCommand(Command &, uint32_t) { return false; }
void sendNetCommand(Command) {}
bool receiveNetCommand(Command &, uint32_t) { return false; }
void bleBegin() {}
void bleUpdate() {}
bool bleHasBonds() { return true; }
void bleSetIdle(bool) {}
bool bleSendToPhone(Command) { return true; }
bool bleSendEvent(const char *) { return true; }
time_t fakeTimeBase = 0;

// ---------- writing the pictures out ----------
extern "C" uint8_t *previewBuffer();      // defined below by the display we hand to ui.cpp

static void dump(const char *name) {
  // one line per row of pixels, '#' lit: the Python script turns these into PNGs
  printf("### %s\n", name);
  const uint8_t *b = previewBuffer();
  for (int y = 0; y < 64; y++) {
    for (int x = 0; x < 128; x++) putchar(b[(y / 8) * 128 + x] & (1 << (y & 7)) ? '#' : '.');
    putchar('\n');
  }
}

static void setupFakes() {
  settings.brightness = 200;
  settings.dimAfterSec = 8;
  settings.sleepAfterMin = 5;
  settings.scrollSpeed = 3;
  settings.showArt = true;
  settings.sound = 2;
  settings.quietHours = true;
  settings.quietFrom = 22;
  settings.quietTo = 7;
  settings.leaveAlert = true;
  settings.peerHello = true;
  settings.sosEnabled = true;
  settings.busy = false;
  settings.stepGoal = 6000;
  strlcpy(settings.clipName, "Kusuma", sizeof(settings.clipName));

  memset(fakeReminders, 0, sizeof(fakeReminders));
  fakeReminders[0] = {true, RK_WATER, 9, 0, 21, 120, 0x7F, 0, "Water"};
  fakeReminders[1] = {true, RK_STRETCH, 10, 0, 19, 60, 0x7F, 2, "Stretch"};
  fakeReminders[2] = {true, RK_BED, 22, 0, 0, 0, 0x7F, -1, "Bedtime"};
  fakeReminders[3] = {false, RK_PILL, 9, 0, 0, 0, 0x7F, -1, "Medicine"};
  memset(fakeHabits, 0, sizeof(fakeHabits));
  strlcpy(fakeHabits[0].label, "Water", sizeof(fakeHabits[0].label));
  fakeHabits[0].streak = 8;
  strlcpy(fakeHabits[1].label, "Read", sizeof(fakeHabits[1].label));
  fakeHabits[1].streak = 3;
  strlcpy(fakeHabits[2].label, "Stretch", sizeof(fakeHabits[2].label));
  fakeHabits[2].streak = 0;

  state.bleConnected = true;
  state.appLinked = true;
  state.hasTrack = true;
  state.playing = true;
  strlcpy(state.title, "Shape of You", sizeof(state.title));
  strlcpy(state.artist, "Ed Sheeran", sizeof(state.artist));
  strlcpy(state.nextTitle, "Perfect", sizeof(state.nextTitle));
  state.durationMs = 233000;
  state.progressMs = 71000;
  state.phoneBattery = 81;
  strlcpy(state.sourceApp, "Spotify", sizeof(state.sourceApp));
  strlcpy(state.wxCond, "rain", sizeof(state.wxCond));
  state.wxTemp = 23;
  state.wxMax = 28;
  strlcpy(state.wxTip, "Take an umbrella", sizeof(state.wxTip));
  state.wxAt = (uint32_t)time(nullptr);   // just arrived, so the clip shows it
}

int main() {
  setupFakes();
  uiBegin();
  fakeMillis = 4000;

  // the idle panda, with the cap it has earned and an umbrella for the rain
  state.playing = false;
  state.hasTrack = false;
  fakeNoteCount = 0;
  uiRender(SCR_PANDA, state, true);
  dump("idle-panda-outfit-weather");

  settings.busy = true;
  uiRender(SCR_PANDA, state, true);
  dump("idle-panda-busy");
  settings.busy = false;

  fakeNoteCount = 2;
  fakeMillis += 1000;
  uiRender(SCR_PANDA, state, true);
  dump("idle-panda-note-waiting");
  fakeNoteCount = 0;

  state.playing = true;
  state.hasTrack = true;
  uiRender(SCR_NOW_PLAYING, state, true);
  dump("now-playing");

  uiHold(1800);
  dump("hold-menu");
  uiHold(3600);
  dump("hold-ring-phone");
  uiHold(4900);
  dump("hold-ring-phone-2");
  uiHold(5200);
  dump("hold-sos");

  uiFindPhone(1200, true);
  dump("find-my-phone");
  uiSos(3, 0);
  dump("sos-countdown");
  uiSos(0, 1);
  dump("sos-sent");
  uiLeaveAlert(500);
  dump("forgot-your-bag");
  uiNightLight(4000);
  dump("night-light");

  uiReminder("Water", RK_WATER, 600, false);
  dump("reminder-water");
  uiReminder("Bedtime", RK_BED, 600, false);
  dump("reminder-bedtime");
  uiReminder("Water", RK_WATER, 600, true);
  dump("reminder-done");
  uiNote("Mum", "Have a lovely day at school!", true, 800);
  dump("note-from-family");
  uiHello("Aarav", 600);
  dump("clip-to-clip-hello");
  uiCelebrate(6410, 600);
  dump("step-goal");

  uiClock(state);
  dump("clock");
  uiSteps(6410, 6000, true, false);
  dump("steps-goal-reached");
  uiSteps(2240, 6000, true, false);
  dump("steps");
  uiWeather(state);
  dump("weather-rain");
  strlcpy(state.wxCond, "sun", sizeof(state.wxCond));
  strlcpy(state.wxTip, "Sunglasses weather", sizeof(state.wxTip));
  uiWeather(state);
  dump("weather-sun");
  uiRender(SCR_PANDA, state, true);
  dump("idle-panda-sunglasses");

  int slots[REMINDER_SLOTS];
  int n = reminderToday(slots, REMINDER_SLOTS);
  uiRemindersList(slots, n, 1);
  dump("reminders-list");
  uiHabitsList(1, false);
  dump("habits");
  uiBreathe(0, 2400, 4000, 2);
  dump("breathe-in");
  uiBreathe(2, 3000, 6000, 2);
  dump("breathe-out");
  uiCard(0, 7, false);
  dump("flashcard-question");
  uiCard(0, 7, true);
  dump("flashcard-answer");
  fakeNoteCount = 2;
  uiNotesList(0);
  dump("notes-list");
  uiBusy(true);
  dump("busy-mode");
  uiOutfits();
  dump("outfits");

  static const char *const ONOFF[] = {"Off", "On"};
  uiChoiceHint("Silent hours", ONOFF, 2, 1, "22:00 - 07:00");
  dump("silent-hours");
  static const char *const GOALS[] = {"off", "3k", "6k", "10k"};
  uiChoiceHint("Step goal", GOALS, 4, 2, "steps a day");
  dump("step-goal-setting");

  static const char *const MENU[] = {"Music player", "Games", "My panda", "My day", "Settings", "Info"};
  uiMenuList(MENU, 6, 3, "Menu");
  dump("menu-main");
  static const char *const DAY[] = {"Reminders", "Habits", "Clock", "Steps", "Weather", "Breathe",
                                    "Flashcards", "Notes", "Night light", "Find my phone", "Back"};
  uiMenuList(DAY, 11, 4, "My day");
  dump("menu-my-day");

  StackGame g;
  g.pile[0] = {44, 40};
  g.pile[1] = {46, 36};
  g.pile[2] = {48, 30};
  g.pile[3] = {50, 26};
  g.kept = 4;
  g.placed = 3;
  g.w = 26;
  g.x = 20;
  g.phase = StackGame::RUNNING;
  uiStack(g);
  dump("bamboo-stack");
  g.phase = StackGame::OVER;
  g.newBest = true;
  g.overAt = fakeMillis;
  uiStack(g);
  dump("bamboo-stack-over");
  return 0;
}
