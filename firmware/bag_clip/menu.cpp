#include "menu.h"
#include "config.h"
#include "settings.h"
#include "ui.h"
#include "dino.h"
#include "stack.h"
#include "motivation.h"
#include "pet.h"
#include "sound.h"
#include "reminders.h"
#include "habits.h"
#include "cards.h"
#include "notes.h"
#include "steps.h"

// The menu is a few short lists ("pages") instead of one long one. Change a label here;
// what it does is in choose(). Each entry either opens a page, opens a view (a screen you
// can do something on), or hands the main loop an action.
enum View : uint8_t {
  V_OFF, V_LIST, V_MUSIC, V_DINO, V_STACK, V_FEED, V_MOTIVATION, V_OUTFITS, V_BUSY,
  V_REMINDERS, V_HABITS, V_CLOCK, V_STEPS, V_WEATHER, V_BREATHE, V_CARDS, V_NOTES,
  V_BRIGHTNESS, V_SOUND, V_QUIET, V_LEAVE, V_PEERS, V_GOAL,
};

enum Page : uint8_t { P_MAIN, P_GAMES, P_PANDA, P_DAY, P_SETTINGS, P_COUNT };
enum Kind : uint8_t { E_VIEW, E_PAGE, E_ACT, E_BACK };

struct Entry { const char *label; uint8_t kind, arg; };

static const Entry MAIN_ITEMS[] = {
  {"Music player", E_VIEW, V_MUSIC}, {"Games", E_PAGE, P_GAMES}, {"My panda", E_PAGE, P_PANDA},
  {"My day", E_PAGE, P_DAY}, {"Settings", E_PAGE, P_SETTINGS},
  {"Info", E_ACT, MENU_INFO}, {"Power off", E_ACT, MENU_POWER_OFF}, {"Exit", E_ACT, MENU_CLOSED},
};
static const Entry GAME_ITEMS[] = {
  {"Panda run", E_VIEW, V_DINO}, {"Bamboo stack", E_VIEW, V_STACK}, {"Back", E_BACK, 0},
};
static const Entry PANDA_ITEMS[] = {
  {"Feed panda", E_VIEW, V_FEED}, {"Outfits", E_VIEW, V_OUTFITS}, {"Motivation", E_VIEW, V_MOTIVATION},
  {"Busy mode", E_VIEW, V_BUSY}, {"Show greeting", E_ACT, MENU_GREETING}, {"Back", E_BACK, 0},
};
static const Entry DAY_ITEMS[] = {
  {"Reminders", E_VIEW, V_REMINDERS}, {"Habits", E_VIEW, V_HABITS}, {"Clock", E_VIEW, V_CLOCK},
  {"Steps", E_VIEW, V_STEPS}, {"Weather", E_VIEW, V_WEATHER}, {"Breathe", E_VIEW, V_BREATHE},
  {"Flashcards", E_VIEW, V_CARDS}, {"Notes", E_VIEW, V_NOTES},
  {"Night light", E_ACT, MENU_NIGHT_LIGHT}, {"Find my phone", E_ACT, MENU_FIND_PHONE}, {"Back", E_BACK, 0},
};
static const Entry SETTING_ITEMS[] = {
  {"Brightness", E_VIEW, V_BRIGHTNESS}, {"Sound", E_VIEW, V_SOUND}, {"Silent hours", E_VIEW, V_QUIET},
  {"Forgot bag", E_VIEW, V_LEAVE}, {"Clip hello", E_VIEW, V_PEERS}, {"Step goal", E_VIEW, V_GOAL},
  {"Back", E_BACK, 0},
};

struct PageDef { const Entry *items; uint8_t count; };
static const PageDef PAGES[P_COUNT] = {
  {MAIN_ITEMS, sizeof(MAIN_ITEMS) / sizeof(Entry)},
  {GAME_ITEMS, sizeof(GAME_ITEMS) / sizeof(Entry)},
  {PANDA_ITEMS, sizeof(PANDA_ITEMS) / sizeof(Entry)},
  {DAY_ITEMS, sizeof(DAY_ITEMS) / sizeof(Entry)},
  {SETTING_ITEMS, sizeof(SETTING_ITEMS) / sizeof(Entry)},
};

// Choices on the little settings screens.
static const uint8_t BRIGHT_LEVELS[] = {40, 120, 255};
static const char *const BRIGHT_NAMES[] = {"Low", "Medium", "High"};
static const char *const SOUND_NAMES[] = {"Off", "Low", "High"};      // settings.sound 0-2
static const char *const ONOFF_NAMES[] = {"Off", "On"};
static const uint16_t GOAL_LEVELS[] = {0, 3000, 6000, 10000};
static const char *const GOAL_NAMES[] = {"off", "3k", "6k", "10k"};

static View view = V_OFF;
static Page page = P_MAIN;
static uint8_t sel = 0;            // highlighted item in the list
static uint8_t quote = 0;          // motivation line on show
static uint8_t brightLevel = 1, goalLevel = 2;
static bool onoff = false;         // the on/off screens work on a copy until you hold
static bool dirty = true;          // redraw at the next loop
static unsigned long lastTouch = 0, lastDraw = 0, lastStep = 0;
static Command pending = CMD_TOGGLE;
static DinoGame game;
static StackGame stackGame;
static FeedResult fed = FEED_YUM;  // what Feed panda said
static unsigned long fedAt = 0;
static int remSlots[REMINDER_SLOTS], remCount = 0, remSel = 0;
static int habitSel = 0;
static unsigned long tickedAt = 0;
static int cardIndex = 0;
static bool cardShowAnswer = false;
static int noteIndex = 0;
static unsigned long breatheAt = 0;
static int breatheCycles = 0;

static void show(View v) { view = v; dirty = true; }

// A random motivation line, never the one already on the screen.
static uint8_t randomQuote() {
  if (MOTIVATION_COUNT < 2) return 0;
  uint8_t q = esp_random() % (MOTIVATION_COUNT - 1);
  return q >= quote ? q + 1 : q;
}

void menuOpen() {
  soundPlay(SND_OPEN);
  view = V_LIST;
  page = P_MAIN;
  sel = 0;
  dirty = true;
  lastTouch = millis();
}

bool menuActive() { return view != V_OFF; }
bool menuTakesPress() { return view == V_DINO || view == V_STACK; }
Command menuCommand() { return pending; }
void menuRedraw() { dirty = true; }

void menuPress() {
  lastTouch = millis();
  if (view == V_STACK) stackTap(stackGame);
  else dinoJump(game);
  dirty = true;
}

static uint8_t nearestBright() {
  uint8_t best = 0;
  for (uint8_t i = 1; i < sizeof(BRIGHT_LEVELS); i++)
    if (abs((int)BRIGHT_LEVELS[i] - settings.brightness) < abs((int)BRIGHT_LEVELS[best] - settings.brightness)) best = i;
  return best;
}

static uint8_t nearestGoal() {
  uint8_t best = 0;
  for (uint8_t i = 1; i < sizeof(GOAL_LEVELS) / sizeof(GOAL_LEVELS[0]); i++)
    if (abs((int)GOAL_LEVELS[i] - (int)settings.stepGoal) < abs((int)GOAL_LEVELS[best] - (int)settings.stepGoal)) best = i;
  return best;
}

// Opens whatever the highlighted item is.
static MenuAction choose(const Entry &e) {
  if (e.kind == E_BACK) { soundPlay(SND_BACK); page = P_MAIN; sel = 0; show(V_LIST); return MENU_NONE; }
  if (e.kind == E_PAGE) { soundPlay(SND_OPEN); page = (Page)e.arg; sel = 0; show(V_LIST); return MENU_NONE; }
  if (e.kind == E_ACT) {
    if (e.arg != MENU_POWER_OFF) soundPlay(SND_OPEN);   // Power off has its own goodbye
    view = V_OFF;
    return (MenuAction)e.arg;
  }
  if (e.arg != V_FEED) soundPlay(SND_OPEN);     // Feed panda makes its own sound
  switch (e.arg) {
    case V_DINO:  dinoReset(game); break;
    case V_STACK: stackReset(stackGame); break;
    case V_FEED:
      fed = petFeed();
      fedAt = millis();
      soundPlay(fed == FEED_FULL ? SND_FULL : SND_FEED);
      break;
    case V_MOTIVATION: quote = randomQuote(); break;
    case V_BRIGHTNESS: brightLevel = nearestBright(); break;
    case V_GOAL:       goalLevel = nearestGoal(); break;
    case V_QUIET:      onoff = settings.quietHours; break;
    case V_LEAVE:      onoff = settings.leaveAlert; break;
    case V_PEERS:      onoff = settings.peerHello; break;
    case V_BUSY:       onoff = settings.busy; break;
    case V_REMINDERS:  remCount = reminderToday(remSlots, REMINDER_SLOTS); remSel = 0; break;
    case V_HABITS:     habitSel = 0; tickedAt = 0; break;
    case V_CARDS:      cardIndex = 0; cardShowAnswer = false; break;
    case V_NOTES:      noteIndex = 0; notesMarkRead(); break;
    case V_BREATHE:    breatheAt = millis(); breatheCycles = 0; break;
    default: break;
  }
  show((View)e.arg);
  return MENU_NONE;
}

// Moves to the next habit that has a label.
static int nextHabit(int from) {
  for (int k = 1; k <= HABIT_SLOTS; k++) {
    int i = (from + k) % HABIT_SLOTS;
    Habit h;
    if (habitGet(i, h)) return i;
  }
  return from;
}

MenuAction menuTaps(int taps) {
  lastTouch = millis();
  dirty = true;
  const PageDef &pg = PAGES[page];
  switch (view) {
    case V_LIST: sel = (sel + 1) % pg.count; soundPlay(SND_TAP); return MENU_NONE;
    case V_MOTIVATION: quote = randomQuote(); soundPlay(SND_TAP); return MENU_NONE;
    case V_BRIGHTNESS:
      brightLevel = (brightLevel + 1) % sizeof(BRIGHT_LEVELS);
      settings.brightness = BRIGHT_LEVELS[brightLevel];   // the main loop applies it at once
      soundPlay(SND_TAP);
      return MENU_NONE;
    case V_SOUND:
      settings.sound = (settings.sound + 1) % 3;
      soundPreview(settings.sound);   // hear the new level (silence for Off)
      return MENU_NONE;
    case V_QUIET: case V_LEAVE: case V_PEERS: case V_BUSY:
      onoff = !onoff;
      soundPlay(SND_TAP);
      return MENU_NONE;
    case V_GOAL:
      goalLevel = (goalLevel + 1) % (sizeof(GOAL_LEVELS) / sizeof(GOAL_LEVELS[0]));
      soundPlay(SND_TAP);
      return MENU_NONE;
    case V_MUSIC:   // the same taps as everywhere else: 1 play/pause, 2 next, 3 previous
      pending = taps == 1 ? CMD_TOGGLE : taps == 2 ? CMD_NEXT : CMD_PREV;
      return MENU_SEND;
    case V_REMINDERS:
      if (remCount == 0) return MENU_NONE;
      if (taps >= 2) {                       // two taps tick it off
        reminderDone(remSlots[remSel]);
        soundPlay(SND_DONE);
      } else {
        remSel = (remSel + 1) % remCount;
        soundPlay(SND_TAP);
      }
      return MENU_NONE;
    case V_HABITS:
      if (taps >= 2) {
        if (habitTick(habitSel)) { soundPlay(SND_DONE); tickedAt = millis(); }
        else soundPlay(SND_FULL);            // already ticked today
      } else {
        habitSel = nextHabit(habitSel);
        soundPlay(SND_TAP);
      }
      return MENU_NONE;
    case V_CARDS:
      if (cardCount() == 0) return MENU_NONE;
      if (cardShowAnswer) { cardIndex = cardsShuffleNext(cardIndex); cardShowAnswer = false; }
      else cardShowAnswer = true;
      soundPlay(SND_TAP);
      return MENU_NONE;
    case V_NOTES:
      if (noteCount() > 1) noteIndex = (noteIndex + 1) % noteCount();
      soundPlay(SND_TAP);
      return MENU_NONE;
    case V_BREATHE:
      breatheAt = millis();                  // start the round again
      breatheCycles = 0;
      soundPlay(SND_TAP);
      return MENU_NONE;
    default: return MENU_NONE;
  }
}

MenuAction menuHold() {
  lastTouch = millis();
  dirty = true;
  // Settings screens keep what you picked when you hold to leave them.
  switch (view) {
    case V_BRIGHTNESS: case V_SOUND: settingsSave(); break;
    case V_QUIET: settings.quietHours = onoff; settingsSave(); break;
    case V_LEAVE: settings.leaveAlert = onoff; settingsSave(); break;
    case V_PEERS: settings.peerHello = onoff; settingsSave(); break;
    case V_BUSY:  settings.busy = onoff; settingsSave(); break;
    case V_GOAL:  settings.stepGoal = GOAL_LEVELS[goalLevel]; settingsSave(); break;
    default: break;
  }
  if (view != V_LIST) { soundPlay(SND_BACK); show(V_LIST); return MENU_NONE; }
  return choose(PAGES[page].items[sel]);
}

MenuAction menuLoop(const AppState &st) {
  unsigned long now = millis();
  bool playing = (view == V_DINO && game.phase == DinoGame::RUNNING) ||
                 (view == V_STACK && stackGame.phase == StackGame::RUNNING);
  if (!playing && now - lastTouch > MENU_TIMEOUT_MS) {
    if (view == V_BRIGHTNESS || view == V_SOUND) settingsSave();
    view = V_OFF;
    return MENU_CLOSED;
  }
  if (view == V_DINO) {
    dinoUpdate(game, now - lastStep);
    if (playing) lastTouch = now;   // a running game never times out
  } else if (view == V_STACK) {
    stackUpdate(stackGame, now - lastStep);
    if (playing) lastTouch = now;
  }
  lastStep = now;

  // How often each screen is redrawn: the games smoothly, the ones with something moving
  // a few times a second, the rest only when something changed.
  unsigned long every = 0;
  switch (view) {
    case V_DINO: case V_STACK: every = 33; break;
    case V_MUSIC: case V_BREATHE: every = 100; break;
    case V_WEATHER: every = 150; break;
    case V_CLOCK: every = 500; break;
    case V_STEPS: every = stepsGoalDoneToday() ? 250 : 0; break;
    case V_OUTFITS: every = 0; break;
    case V_FEED: every = (now - fedAt < 3400) ? 150 : 0; break;
    default: break;
  }
  if (!dirty && !(every && now - lastDraw >= every)) return MENU_NONE;
  dirty = false;
  lastDraw = now;

  char hint[24];
  switch (view) {
    case V_LIST: {
      const char *labels[12];
      int n = min<int>(PAGES[page].count, 12);
      for (int i = 0; i < n; i++) labels[i] = PAGES[page].items[i].label;
      static const char *const TITLES[P_COUNT] = {"Menu", "Games", "My panda", "My day", "Settings"};
      uiMenuList(labels, n, sel, TITLES[page]);
      break;
    }
    case V_MUSIC:      uiMusic(st); break;
    case V_DINO:       uiDino(game); break;
    case V_STACK:      uiStack(stackGame); break;
    case V_FEED:       uiFeed(fed, petStreak(), now - fedAt); break;
    case V_MOTIVATION: uiMotivation(MOTIVATION[quote], quote + 1, MOTIVATION_COUNT); break;
    case V_OUTFITS:    uiOutfits(); break;
    case V_BUSY:       uiBusy(onoff); break;
    case V_REMINDERS:  uiRemindersList(remSlots, remCount, remSel); break;
    case V_HABITS:     uiHabitsList(habitSel, tickedAt && now - tickedAt < 2000); break;
    case V_CLOCK:      uiClock(st); break;
    case V_STEPS:      uiSteps(stepsToday(), settings.stepGoal, stepsHaveCount(), stepsSensorFitted()); break;
    case V_WEATHER:    uiWeather(st); break;
    case V_CARDS:      uiCard(cardIndex, cardCount(), cardShowAnswer); break;
    case V_NOTES:      uiNotesList(noteIndex); break;
    case V_BREATHE: {
      // in -> hold -> out, over and over; the panda's belly follows along
      unsigned long cycle = BREATHE_IN_MS + BREATHE_HOLD_MS + BREATHE_OUT_MS;
      unsigned long t = now - breatheAt;
      breatheCycles = (int)(t / cycle);
      unsigned long inCycle = t % cycle;
      uint8_t phase = inCycle < BREATHE_IN_MS ? 0 : inCycle < BREATHE_IN_MS + BREATHE_HOLD_MS ? 1 : 2;
      unsigned long len = phase == 0 ? BREATHE_IN_MS : phase == 1 ? BREATHE_HOLD_MS : BREATHE_OUT_MS;
      unsigned long into = phase == 0 ? inCycle : phase == 1 ? inCycle - BREATHE_IN_MS
                                                             : inCycle - BREATHE_IN_MS - BREATHE_HOLD_MS;
      static uint8_t lastPhase = 9;
      if (phase != lastPhase) {
        lastPhase = phase;
        if (phase == 0) soundPlay(SND_BREATHE_IN);
        else if (phase == 2) soundPlay(SND_BREATHE_OUT);
      }
      uiBreathe(phase, into, len, breatheCycles);
      break;
    }
    case V_BRIGHTNESS: uiChoice("Brightness", BRIGHT_NAMES, sizeof(BRIGHT_LEVELS), brightLevel); break;
    case V_SOUND:      uiChoice("Sound", SOUND_NAMES, 3, settings.sound); break;
    case V_QUIET:
      snprintf(hint, sizeof(hint), "%02u:00 - %02u:00", settings.quietFrom, settings.quietTo);
      uiChoiceHint("Silent hours", ONOFF_NAMES, 2, onoff ? 1 : 0, hint);
      break;
    case V_LEAVE:      uiChoiceHint("Forgot bag", ONOFF_NAMES, 2, onoff ? 1 : 0, "beep when the phone goes"); break;
    case V_PEERS:      uiChoiceHint("Clip hello", ONOFF_NAMES, 2, onoff ? 1 : 0, settings.clipName); break;
    case V_GOAL:       uiChoiceHint("Step goal", GOAL_NAMES, 4, goalLevel, "steps a day"); break;
    default: break;
  }
  return MENU_NONE;
}
