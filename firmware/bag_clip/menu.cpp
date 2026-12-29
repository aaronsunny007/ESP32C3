#include "menu.h"
#include "config.h"
#include "settings.h"
#include "ui.h"
#include "dino.h"
#include "motivation.h"
#include "pet.h"
#include "sound.h"
#include "reminders.h"

// The list, in the order it shows. Change a label here; the behaviour is in menuHold().
enum Item : uint8_t { IT_MUSIC, IT_DINO, IT_FEED, IT_REMINDERS, IT_MOTIVATION, IT_GREETING, IT_BRIGHTNESS, IT_SOUND, IT_INFO, IT_POWER, IT_EXIT, IT_COUNT };
static const char *const LABELS[IT_COUNT] = {
  "Music player", "Panda run", "Feed panda", "Reminders", "Motivation", "Show greeting", "Brightness", "Sound", "Info", "Power off", "Exit",
};

// Brightness steps the Brightness screen cycles through (OLED contrast 1-255).
static const uint8_t BRIGHT_LEVELS[] = {40, 120, 255};
static const char *const BRIGHT_NAMES[] = {"Low", "Medium", "High"};
static const char *const SOUND_NAMES[] = {"Off", "Low", "High"};   // settings.sound 0-2

enum View : uint8_t { V_OFF, V_LIST, V_MUSIC, V_DINO, V_FEED, V_MOTIVATION, V_BRIGHTNESS, V_SOUND, V_REMINDERS };
static View view = V_OFF;
static uint8_t sel = 0;            // highlighted item in the list
static uint8_t remSel = 0;         // Reminders: which upcoming one is on the screen
static uint8_t quote = 0;          // motivation line on show
static uint8_t brightLevel = 1;
static bool dirty = true;          // redraw at the next loop
static unsigned long lastTouch = 0, lastDraw = 0, lastStep = 0;
static Command pending = CMD_TOGGLE;
static DinoGame game;
static FeedResult fed = FEED_YUM;  // what Feed panda said
static unsigned long fedAt = 0;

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
  sel = 0;
  dirty = true;
  lastTouch = millis();
}

bool menuActive() { return view != V_OFF; }
bool menuTakesPress() { return view == V_DINO; }
Command menuCommand() { return pending; }
void menuRedraw() { dirty = true; }

void menuPress() {
  lastTouch = millis();
  dinoJump(game);
  dirty = true;
}

static uint8_t nearestBright() {
  uint8_t best = 0;
  for (uint8_t i = 1; i < sizeof(BRIGHT_LEVELS); i++)
    if (abs((int)BRIGHT_LEVELS[i] - settings.brightness) < abs((int)BRIGHT_LEVELS[best] - settings.brightness)) best = i;
  return best;
}

MenuAction menuTaps(int taps) {
  lastTouch = millis();
  dirty = true;
  switch (view) {
    case V_LIST: sel = (sel + 1) % IT_COUNT; soundPlay(SND_TAP); return MENU_NONE;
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
    case V_REMINDERS: {
      int n = remindersUpcomingCount();
      if (n > 0) remSel = (remSel + 1) % n;
      soundPlay(SND_TAP);
      return MENU_NONE;
    }
    case V_MUSIC:   // the same taps as everywhere else: 1 play/pause, 2 next, 3 previous
      pending = taps == 1 ? CMD_TOGGLE : taps == 2 ? CMD_NEXT : CMD_PREV;
      return MENU_SEND;
    default: return MENU_NONE;
  }
}

MenuAction menuHold() {
  lastTouch = millis();
  dirty = true;
  if (view == V_BRIGHTNESS || view == V_SOUND) settingsSave();   // keep the new setting after sleep
  if (view != V_LIST) { soundPlay(SND_BACK); show(V_LIST); return MENU_NONE; }
  if (sel != IT_FEED && sel != IT_POWER) soundPlay(SND_OPEN);   // those two make their own sound
  switch (sel) {
    case IT_MUSIC:      show(V_MUSIC); return MENU_NONE;
    case IT_DINO:       dinoReset(game); show(V_DINO); return MENU_NONE;
    case IT_FEED:
      fed = petFeed(); fedAt = millis();
      soundPlay(fed == FEED_FULL ? SND_FULL : SND_FEED);
      show(V_FEED); return MENU_NONE;
    case IT_REMINDERS:  remSel = 0; show(V_REMINDERS); return MENU_NONE;
    case IT_MOTIVATION: quote = randomQuote(); show(V_MOTIVATION); return MENU_NONE;
    case IT_BRIGHTNESS: brightLevel = nearestBright(); show(V_BRIGHTNESS); return MENU_NONE;
    case IT_SOUND:      show(V_SOUND); return MENU_NONE;
    case IT_GREETING:   view = V_OFF; return MENU_GREETING;
    case IT_INFO:       view = V_OFF; return MENU_INFO;
    case IT_POWER:      view = V_OFF; return MENU_POWER_OFF;
    default:            view = V_OFF; return MENU_CLOSED;   // Exit
  }
}

MenuAction menuLoop(const AppState &st) {
  unsigned long now = millis();
  bool playing = view == V_DINO && game.phase == DinoGame::RUNNING;
  if (!playing && now - lastTouch > MENU_TIMEOUT_MS) {
    if (view == V_BRIGHTNESS || view == V_SOUND) settingsSave();
    view = V_OFF;
    return MENU_CLOSED;
  }
  if (view == V_DINO) {
    dinoUpdate(game, now - lastStep);
    if (playing) lastTouch = now;   // a running game never times out
  }
  lastStep = now;

  // How often each screen is redrawn: the game and the player at the full frame rate, the
  // rest only when something changed, or while it is still gliding into place.
  unsigned long every = (view == V_DINO || view == V_MUSIC || uiAnimating()) ? FRAME_MS
                        : (view == V_FEED && now - fedAt < 3400) ? 150 : 0;
  if (!dirty && !(every && now - lastDraw >= every)) return MENU_NONE;
  dirty = false;
  lastDraw = now;
  switch (view) {
    case V_LIST:       uiMenuList(LABELS, IT_COUNT, sel); break;
    case V_MUSIC:      uiMusic(st); break;
    case V_DINO:       uiDino(game); break;
    case V_FEED:       uiFeed(fed, petStreak(), now - fedAt); break;
    case V_MOTIVATION: uiMotivation(MOTIVATION[quote], quote + 1, MOTIVATION_COUNT); break;
    case V_BRIGHTNESS: uiChoice("Brightness", BRIGHT_NAMES, sizeof(BRIGHT_LEVELS), brightLevel); break;
    case V_SOUND:      uiChoice("Sound", SOUND_NAMES, 3, settings.sound); break;
    case V_REMINDERS: {
      int n = remindersUpcomingCount();
      int i = remSel < n ? remSel : n - 1;
      const Reminder *r = n > 0 ? remindersUpcomingAt(i) : nullptr;
      if (r) uiReminderEntry(r->text, r->at, i, n);
      else uiReminderEntry(nullptr, 0, 0, 0);
      break;
    }
    default: break;
  }
  return MENU_NONE;
}
