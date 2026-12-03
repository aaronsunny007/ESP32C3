/*
 * ESP32-C3 "Now Playing" Bag Clip — firmware v3 (Bluetooth only)
 *
 * The clip talks to your phone over Bluetooth LE only. The Bag Clip Android app
 * (phone-app/) reads what's playing on the phone (Spotify or any music app) and sends
 * title, artist, next up, progress and album art; taps on the clip go back to the app,
 * which plays/pauses/skips on the phone. The app also sends the time, the weather, your
 * steps, your reminders, your habits, flashcards and notes from the family. No Wi-Fi, no
 * hotspot, no Spotify keys.
 * See PROJECT.md for wiring, libraries and the app.
 *
 * Board:     ESP32C3 Dev Module, USB CDC On Boot: Enabled,
 *            Partition Scheme: Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)
 * Libraries: Adafruit SSD1306, Adafruit GFX Library, NimBLE-Arduino 2.x
 *            (Wi-Fi mode also: ArduinoJson 7.x, TJpg_Decoder)
 *
 * Touch pad (TTP223 on GPIO3):
 *   1 tap -> play / pause    2 taps -> next    3 taps -> previous
 *   (on the idle panda: 1 tap pets it, a paused song starts again, and 3 taps switch the
 *    night light on - a white screen to find things by)
 *   hold -> a meter appears and tells you what letting go will do:
 *     1.5 s the menu, 3 s ring my phone, 5 s SOS (your phone sends your place to your
 *     contact after a countdown you can stop with a tap)
 *   In the menu a tap moves to the next item and a hold chooses it; inside an item a hold
 *   goes back. The menu has pages: Games, My panda, My day, Settings.
 *   tap while asleep -> wake
 *   Reminders (water, medicine, stretch, bedtime) wake the clip by themselves; a tap says
 *   "done" and ticks off the habit. Silent hours flash the screen instead of beeping.
 *   Sounds (piezo buzzer on GPIO10, sound.cpp): taps, menu, the games, the panda's moods,
 *   the birthday tune, reminders, notes, low battery. Menu -> Settings -> Sound: Off /
 *   Low / High. The app's "Ring my clip" makes it ring until the pad is tapped.
 *   at switch-on: greeting screens ("Happy birthday Kusuma." with the cap on -> the paw takes *   the cap off -> "From your lovely panda"); GREETING_ENABLED in config.h
 *   one tap each, then the clip works as above
 */

#include "esp_sleep.h"
#include "driver/gpio.h"
#include "config.h"
#include "settings.h"
#include "state.h"
#include "battery.h"
#include "ui.h"
#include "ble_link.h"
#include "menu.h"
#include "pet.h"
#include "sound.h"
#include "reminders.h"
#include "habits.h"
#include "cards.h"
#include "notes.h"
#include "steps.h"
#include "peers.h"
#include <time.h>

static unsigned long lastActivity = 0, idleScreenSince = 0, lastPlayingAt = 0, infoUntil = 0;
static unsigned long pressStart = 0, lastTapTime = 0;
static int tapCount = 0;
static bool lastTouch = false, longFired = false, ignoreUntilRelease = false;
static bool pressTaken = false;      // the dino game used this press as a jump: not a tap
static bool holdShowing = false;     // the hold meter is on the screen
static bool sosFired = false;        // this hold has already started an SOS
static Screen lastScreen = SCR_PANDA;

// Power-on greeting, one tap per screen: 0 = birthday, 1 = "from your panda", 2 = done.
// Kept in RTC memory, so it survives deep sleep (a tap wakes it on the same screen) and
// starts again from the first screen only when the clip is switched off and on.
#define GREET_DONE 2
RTC_DATA_ATTR static uint8_t greetStage = GREETING_ENABLED ? 0 : GREET_DONE;
static int8_t greetShown = -1;        // which greeting screen is on the OLED right now
static bool forceRedraw = false;      // repaint the normal screen once the greeting ends
static bool screenIsOff = false;      // idle long enough: the OLED is switched off (SCREEN_OFF_SEC)
static TaskHandle_t loopTask = nullptr;

// A touch wakes the main loop at once, so it can doze for LOOP_IDLE_MS while idle
// without missing a quick tap.
static void IRAM_ATTR touchIsr() {
  BaseType_t woken = pdFALSE;
  if (loopTask) vTaskNotifyGiveFromISR(loopTask, &woken);
  portYIELD_FROM_ISR(woken);
}
static int8_t greetSounded = -1;      // which greeting screen has played its tune
static unsigned long ringStart = 0;   // Ring my clip
static bool ringShown = false;
RTC_DATA_ATTR static uint32_t hungryChirpAt = 0;   // clock seconds of the last hungry chirp
RTC_DATA_ATTR static bool battWarned = false;

// ---------- the screens that take over the whole display for a moment ----------
// Each one (Alert in ui.h) is drawn by the loop over whatever was underneath, like
// "Ring my clip", and ends on a tap or after its own time; the tap goes to alertTap().
static Alert alert = AL_NONE;
static unsigned long alertSince = 0, alertSoundAt = 0;
static int alertSlot = -1;            // which reminder is showing
static bool reminderTicked = false;   // "Done!" on the reminder screen
static int sosStage = 0;              // 0 counting down, 1 sent, 2 no phone, 3 called off
static unsigned long sosStageAt = 0;
static bool findPhoneLinked = false;
static char helloName[13] = "";
static uint32_t shownNoteVersion = 0;
static int pendingReminder = -1;      // a reminder found while waking up
static bool wokeForReminder = false;  // the timer woke us for it: go back to sleep after
static bool touchedSinceWake = false;

// Bench test without a breadboard (config.h TOUCH_VCC_PIN / TOUCH_GND_PIN): the touch pad
// is powered from two spare pins instead of the board's single 3.3 V and G pins.
static void touchPadPowerOn() {
#if TOUCH_VCC_PIN >= 0
  gpio_hold_dis((gpio_num_t)TOUCH_VCC_PIN);   // let go of the level held through sleep
  pinMode(TOUCH_VCC_PIN, OUTPUT);
  digitalWrite(TOUCH_VCC_PIN, HIGH);
#endif
#if TOUCH_GND_PIN >= 0
  gpio_hold_dis((gpio_num_t)TOUCH_GND_PIN);
  pinMode(TOUCH_GND_PIN, OUTPUT);
  digitalWrite(TOUCH_GND_PIN, LOW);
#endif
#if TOUCH_VCC_PIN >= 0 || TOUCH_GND_PIN >= 0
  gpio_deep_sleep_hold_dis();
  delay(TOUCH_WARMUP_MS);                     // the pad calibrates itself when it powers up
#endif
}

// Keep those pins driving while the chip sleeps, or the pad would lose power and a tap
// could never wake the clip.
static void touchPadHoldForSleep() {
#if TOUCH_VCC_PIN >= 0
  gpio_hold_en((gpio_num_t)TOUCH_VCC_PIN);
#endif
#if TOUCH_GND_PIN >= 0
  gpio_hold_en((gpio_num_t)TOUCH_GND_PIN);
#endif
#if TOUCH_VCC_PIN >= 0 || TOUCH_GND_PIN >= 0
  gpio_deep_sleep_hold_en();
#endif
}

static void markActivity() {
  lastActivity = millis();
  idleScreenSince = millis();   // also undims the screen
}

static void startAlert(Alert a) {
  alert = a;
  alertSince = millis();
  alertSoundAt = 0;
  markActivity();
}

static void endAlert() {
  if (alert == AL_NONE) return;
  if (alert == AL_NIGHT_LIGHT) uiSetContrast(settings.brightness);
  alert = AL_NONE;
  alertSlot = -1;
  forceRedraw = true;
  greetShown = -1;
  menuRedraw();
  markActivity();
}

// Deep sleep until the pad is tapped, or until the next reminder is due. If the pad is
// still pressed (a finger, or the bag squashing it), a "wake when pressed" would fire at
// once and loop, so instead the clip checks again every STUCK_PAD_RECHECK_S seconds until
// the pad is free.
static void sleepNow() {
  detachInterrupt(TOUCH_PIN);
  touchPadHoldForSleep();
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  if (digitalRead(TOUCH_PIN) == HIGH) {
    esp_sleep_enable_timer_wakeup(STUCK_PAD_RECHECK_S * 1000000ULL);
  } else {
    esp_deep_sleep_enable_gpio_wakeup(1ULL << TOUCH_PIN, ESP_GPIO_WAKEUP_GPIO_HIGH);
    uint32_t next = reminderNextDelaySec();          // wake up in time to remind you
    if (next) esp_sleep_enable_timer_wakeup((uint64_t)next * 1000000ULL);
  }
  esp_deep_sleep_start();
}

static void enterDeepSleep(const char *line1, const char *line2) {
  bool battLow = strcmp(line1, "Battery low") == 0;
  if (battLow) soundPlay(SND_BATT_LOW);
  else if (strcmp(line1, "Power off") == 0) soundPlay(SND_POWER_OFF);
  // Tell the app this is on purpose, so it doesn't shout "You forgot your bag!".
  bleSendEvent("sleeping");
  uiSetContrast(settings.brightness);
  uiMessage(line1, line2);
  delay(battLow ? 4000 : 1200);
  uiOff();
  soundStop();

  // Give a finger on the pad a moment to lift.
  unsigned long t0 = millis();
  while (digitalRead(TOUCH_PIN) == HIGH && millis() - t0 < 3000) delay(10);

  sleepNow();
}

// A play control from the touch pad or the app.
static void dispatchCommand(Command c) {
  AppState st = stateGet();
  bool viaPhone = bleSendToPhone(c);
  if (!viaPhone) {
    stateToast(st.bleConnected ? "Open the Bag Clip app" : "Phone not connected");
    return;
  }
  if (c == CMD_TOGGLE || c == CMD_PLAY || c == CMD_PAUSE) {
    // Flip the icon straight away; the phone confirms it a moment later.
    bool wantPlay = (c == CMD_PLAY) || (c == CMD_TOGGLE && !st.playing);
    stateLock();
    AppState &s = stateRef();
    if (s.playing) s.progressMs += (long)(millis() - s.progressStamp);
    s.progressStamp = millis();
    s.playing = wantPlay;
    stateUnlock();
  } else if (c == CMD_NEXT && viaPhone) {
    stateToast("Next");
  } else if (c == CMD_PREV && viaPhone) {
    stateToast("Previous");
  }
}

// The click for a play control from the pad: one, two rising, or two falling.
static void tapSound(Command c) { soundPlay(c == CMD_NEXT ? SND_NEXT : c == CMD_PREV ? SND_PREV : SND_TAP); }

// An alert's sound, or a flash of the screen during silent hours (or with sound off).
static void alertSound(Sound s) {
  if (!soundAlert(s)) uiFlash();
}

// ---------- the things a hold can start ----------
static void startFindPhone() {
  findPhoneLinked = bleSendEvent("findphone");
  startAlert(AL_FIND_PHONE);
  if (findPhoneLinked) soundPlay(SND_FIND_PHONE);
}

static void stopFindPhone() {
  if (findPhoneLinked) bleSendEvent("findphonestop");
  endAlert();
}

static void startSos() {
  if (!settings.sosEnabled) { stateToast("SOS is switched off"); return; }
  sosStage = 0;
  sosStageAt = millis();
  startAlert(AL_SOS);
  soundAlert(SND_SOS);
}

static void startNightLight() {
  startAlert(AL_NIGHT_LIGHT);
  uiSetContrast(255);
  soundPlay(SND_TAP);
}

static void startReminder(int slot) {
  reminderShown(slot);
  alertSlot = slot;
  reminderTicked = false;
  startAlert(AL_REMINDER);
  alertSound(reminderKindOf(slot) == RK_BED ? SND_BEDTIME : SND_REMINDER);
}

// True when an alert took the tap, so it isn't a play control as well.
static bool alertTap(int taps) {
  switch (alert) {
    case AL_NONE: return false;
    case AL_FIND_PHONE: stopFindPhone(); return true;
    case AL_SOS:
      if (sosStage == 0) { sosStage = 3; sosStageAt = millis(); soundPlay(SND_BACK); }
      else endAlert();
      return true;
    case AL_REMINDER:
      if (!reminderTicked && alertSlot >= 0) {
        reminderDone(alertSlot);
        reminderTicked = true;
        alertSince = millis();
        soundPlay(SND_DONE);
      } else {
        endAlert();
      }
      return true;
    case AL_NOTE: notesMarkRead(); endAlert(); return true;
    default: endAlert(); return true;
  }
}

// Does what the menu asked for after a touch or a timeout.
static void handleMenu(MenuAction a) {
  switch (a) {
    case MENU_CLOSED: forceRedraw = true; break;
    case MENU_SEND: tapSound(menuCommand()); sendCommand(menuCommand()); break;
    case MENU_GREETING: greetStage = 0; greetShown = -1; greetSounded = -1; break;   // the loop draws it again
    case MENU_INFO: infoUntil = millis() + INFO_SCREEN_MS; forceRedraw = true; break;
    case MENU_POWER_OFF: enterDeepSleep("Power off", "Tap to turn on"); break;
    case MENU_NIGHT_LIGHT: startNightLight(); break;
    case MENU_FIND_PHONE: startFindPhone(); break;
    default: break;
  }
}

static void handleTouch() {
  bool down = digitalRead(TOUCH_PIN) == HIGH;
  unsigned long now = millis();
#if TOUCH_DEBUG
  // Prints every edge the pin actually produces, so a pad that lights its own LED but
  // never reaches the chip can be told apart from one the firmware is ignoring.
  static int lastLogged = -1;
  if ((int)down != lastLogged) {
    lastLogged = (int)down;
    Serial.printf("[touch] pin %d is %s\n", TOUCH_PIN, down ? "HIGH (pressed)" : "LOW (released)");
  }
#endif
  if (ignoreUntilRelease) {          // the touch that woke us up
    if (!down) ignoreUntilRelease = false;
    lastTouch = down;
    return;
  }
  if (down && !lastTouch && soundRinging()) {   // Ring my clip: a touch stops it
    soundRingStop();
    ignoreUntilRelease = true;
    lastTouch = down;
    markActivity();
    return;
  }
  if (down && !lastTouch && screenIsOff) {   // the screen is off: this touch only turns it on
    ignoreUntilRelease = true;
    lastTouch = down;
    markActivity();
    return;
  }
  if (down && !lastTouch) {
    pressStart = now;
    longFired = false;
    pressTaken = false;
    sosFired = false;
    touchedSinceWake = true;
    markActivity();
    if (menuActive() && menuTakesPress()) { menuPress(); pressTaken = true; }   // the game reacts at once
  }
  if (down && !pressTaken) {
    unsigned long held = now - pressStart;
    if (menuActive() || greetStage < GREET_DONE) {
      // In the menu (and during the greeting) a hold still does its old job straight away.
      if (!longFired && held > LONG_PRESS_MS) {
        longFired = true;
        tapCount = 0;
        if (greetStage >= GREET_DONE) handleMenu(menuHold());
      }
    } else if (!longFired) {
      // On the normal screens the meter appears, and letting go does what it says.
      // (longFired means this same press already chose something in the menu - e.g. Exit,
      //  which closed it - so it must not start a second gesture.)
      if (held > HOLD_MENU_MS) {
        if (!holdShowing) { holdShowing = true; endAlert(); }
        tapCount = 0;
      }
      if (held >= HOLD_SOS_MS && !sosFired) {   // an SOS doesn't wait for you to let go
        sosFired = true;
        holdShowing = false;
        startSos();
      }
    }
  }
  if (!down && lastTouch && holdShowing) {      // let go of the meter
    holdShowing = false;
    forceRedraw = true;
    unsigned long held = now - pressStart;
    if (held < HOLD_PHONE_MS) menuOpen();
    else startFindPhone();
    lastTouch = down;
    markActivity();
    return;
  }
  if (!down && lastTouch && !longFired && !pressTaken && !sosFired && now - pressStart > 30) {   // 30 ms debounce
    tapCount++;
    lastTapTime = now;
  }
  lastTouch = down;

  if (tapCount > 0 && !down && now - lastTapTime > TAP_WINDOW_MS) {
    int taps = tapCount;
    tapCount = 0;
    markActivity();
    if (alertTap(taps)) return;      // a reminder, a note, the night light... took it
    if (greetStage < GREET_DONE) {   // during the greeting a tap only moves to the next screen
      if (greetStage == 1) soundPlay(SND_TAP);   // (0 -> 1 has the cap-off sound)
      greetStage++;
      if (greetStage == GREET_DONE) forceRedraw = true;
      return;
    }
    if (menuActive()) {
      handleMenu(menuTaps(taps));
    } else if (taps == 1 && lastScreen == SCR_PANDA) {
      // One tap on the idle panda pets it (it giggles); a paused song also starts again.
      // To start music when nothing is loaded: menu -> Music player -> tap.
      petPat();
      soundPlay(SND_GIGGLE);
      forceRedraw = true;
      if (stateGet().hasTrack) sendCommand(CMD_TOGGLE);
    } else if (taps >= 3 && lastScreen == SCR_PANDA) {
      startNightLight();             // three taps on the idle panda: a white screen
    } else {
      Command c = taps == 1 ? CMD_TOGGLE : taps == 2 ? CMD_NEXT : CMD_PREV;
      tapSound(c);
      sendCommand(c);
    }
  }
}

static Screen pickScreen(const AppState &st) {
  unsigned long now = millis();
  if (st.blePasskey) return SCR_PASSKEY;
  if ((long)(infoUntil - now) > 0) return SCR_INFO;
  if (st.playing) return SCR_NOW_PLAYING;
  if (st.hasTrack && lastPlayingAt && now - lastPlayingAt < PAUSED_TO_PANDA_MS) return SCR_NOW_PLAYING;
  if (!st.bleConnected && !bleHasBonds()) return SCR_SETUP;   // never paired: show how
  return SCR_PANDA;
}

// Draws the alert that is up and deals with its timeout. True = it owns the screen now.
static bool runAlert(const AppState &st) {
  if (alert == AL_NONE) return false;
  if (st.blePasskey) return false;            // the phone needs to show its PIN
  unsigned long now = millis(), ms = now - alertSince;
  lastActivity = now;                         // no sleeping while something is on the screen
  if (alert != AL_NIGHT_LIGHT) uiSetContrast(settings.brightness);
  switch (alert) {
    case AL_FIND_PHONE:
      if (findPhoneLinked && now - alertSoundAt > 1500) { alertSoundAt = now; soundPlay(SND_FIND_PHONE); }
      uiFindPhone(ms, findPhoneLinked);
      if (ms > (findPhoneLinked ? FIND_PHONE_MS : 4000UL)) stopFindPhone();
      break;
    case AL_SOS: {
      int left = SOS_COUNTDOWN_S - (int)((now - sosStageAt) / 1000);
      if (sosStage == 0) {
        if (now - alertSoundAt > 1200) { alertSoundAt = now; soundAlert(SND_SOS); }
        if (left <= 0) {
          bool sent = bleSendEvent("sos");    // the app looks up where you are and sends it
          sosStage = sent ? 1 : 2;
          sosStageAt = now;
        }
      } else if (now - sosStageAt > 5000) {
        endAlert();
        break;
      }
      uiSos(left, sosStage);
      break;
    }
    case AL_LEAVE:
      if (now - alertSoundAt > 1600) { alertSoundAt = now; alertSound(SND_LEAVE); }
      uiLeaveAlert(ms);
      if (ms > LEAVE_ALERT_MS) endAlert();
      break;
    case AL_NIGHT_LIGHT:
      uiSetContrast(255);
      uiNightLight(ms);
      if (ms > NIGHT_LIGHT_MS) endAlert();
      break;
    case AL_REMINDER:
      uiReminder(reminderLabel(alertSlot), reminderKindOf(alertSlot), ms, reminderTicked);
      if (reminderTicked ? ms > 1800UL : ms > REMINDER_SHOW_MS) {
        bool goBackToSleep = wokeForReminder && !touchedSinceWake;
        endAlert();
        if (goBackToSleep) enterDeepSleep("Sleeping...", "Tap to wake");
      }
      break;
    case AL_NOTE: {
      Note n;
      if (!noteGet(0, n)) { endAlert(); break; }
      uiNote(n.from, n.text, n.heart, ms);
      if (ms > NOTE_SHOW_MS) { notesMarkRead(); endAlert(); }
      break;
    }
    case AL_HELLO:
      uiHello(helloName, ms);
      if (ms > PEER_SHOW_MS) endAlert();
      break;
    case AL_GOAL:
      uiCelebrate(stepsToday(), ms);
      if (ms > 6000UL) endAlert();
      break;
    default: endAlert(); break;
  }
  delay(5);
  return true;
}

// Reminders, notes, hellos and the step goal: anything that should interrupt the screen.
static void checkThingsToSay(const AppState &st) {
  if (alert != AL_NONE || holdShowing || menuActive() || greetStage < GREET_DONE) return;
  if (st.blePasskey || st.otaActive || soundRinging()) return;

  if (pendingReminder >= 0) {                 // found while waking up
    int slot = pendingReminder;
    pendingReminder = -1;
    startReminder(slot);
    return;
  }
  if (notesVersion() != shownNoteVersion) {   // a note from the family just arrived
    shownNoteVersion = notesVersion();
    startAlert(AL_NOTE);
    alertSound(SND_NOTE_IN);
    return;
  }
  if (stepsGoalJustReached()) {
    startAlert(AL_GOAL);
    soundPlay(SND_GOAL);
    return;
  }
  if (peersHello(helloName, sizeof(helloName))) {
    startAlert(AL_HELLO);
    alertSound(SND_HELLO);
    return;
  }
  static unsigned long lastReminderCheck = 0;
  if (millis() - lastReminderCheck > 1000) {
    lastReminderCheck = millis();
    int due = reminderDue();
    if (due >= 0) startReminder(due);
  }
}

// "You forgot your bag!": the app was linked and has gone quiet. A short blip in the link
// doesn't count, and the clip says nothing when it put itself to sleep (it tells the app).
static void checkLeftBehind(const AppState &st) {
  static bool wasLinked = false;
  static unsigned long lostAt = 0;
  unsigned long now = millis();
  if (st.appLinked) { wasLinked = true; lostAt = 0; return; }
  if (wasLinked && lostAt == 0) lostAt = now;
  if (!lostAt || now - lostAt < LEAVE_GRACE_MS) return;
  lostAt = 0;
  wasLinked = false;
  if (!settings.leaveAlert || settings.busy || alert != AL_NONE || greetStage < GREET_DONE) return;
  startAlert(AL_LEAVE);
  alertSound(SND_LEAVE);
}

void setup() {
  setCpuFrequencyMhz(CPU_MHZ_BLE_ONLY);
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT_PULLDOWN);   // reads "not touched" if the TTP223 isn't wired yet
  touchPadPowerOn();                    // only does anything with TOUCH_VCC_PIN set
  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  bool wokeFromTouch = cause == ESP_SLEEP_WAKEUP_GPIO;
  bool wokeFromTimer = cause == ESP_SLEEP_WAKEUP_TIMER;
  ignoreUntilRelease = digitalRead(TOUCH_PIN) == HIGH;

  settingsBegin();
  soundBegin();
  petBegin();
  habitsBegin();
  remindersBegin();
  cardsBegin();
  notesBegin();
  shownNoteVersion = notesVersion();

  // The timer woke us: either a reminder is due, or the pad was stuck down when we went
  // to sleep. Nothing due means nobody needs the screen, so go straight back to sleep.
  if (wokeFromTimer) {
    pendingReminder = reminderDue();
    if (pendingReminder < 0) sleepNow();
    wokeForReminder = true;
  }

  stateBegin();
  uiBegin();
  stepsBegin();
  if (!wokeFromTouch && !wokeFromTimer) greetStage = GREETING_ENABLED ? 0 : GREET_DONE;   // switched on: start from the top
  if (greetStage < GREET_DONE) {
    uiGreeting(greetStage);
    greetShown = greetStage;
    if (greetStage == 0) soundPlay(SND_BIRTHDAY);
    greetSounded = greetStage;
  } else if (!wokeForReminder) {
    uiMessage(wokeFromTouch ? "Waking up..." : "Bag Clip", "v" FW_VERSION);
  }

  batteryBegin();
  // Three readings must agree before we refuse to boot: a single low sample used to sleep
  // a full battery on every switch-on and every tap-wake.
  if (batteryConfirmCritical()) {
    enterDeepSleep("Battery low", "Charge or switch off");
  }

  bleBegin();
  peersBegin();
  loopTask = xTaskGetCurrentTaskHandle();
  attachInterrupt(TOUCH_PIN, touchIsr, RISING);
  markActivity();
}

// Where the battery actually goes. A multimeter in series at the switch gives the current
// for one state; this gives the share of time spent in each, so the two together predict
// mAh per day. Printed over USB only -- it costs nothing when nothing is listening.
// Set DUTY_REPORT_MS 0 in config.h to switch it off.
static void dutyReport(unsigned long now, Screen screen, const AppState &st,
                       bool dim, bool off, unsigned long dozed) {
#if DUTY_REPORT_MS
  static unsigned long bright = 0, dimmed = 0, dark = 0, playing = 0, doze = 0;
  static unsigned long lastTick = 0, lastPrint = 0, drawsAt = 0;
  if (lastTick == 0) { lastTick = lastPrint = now; return; }
  unsigned long slice = now - lastTick;
  lastTick = now;
  if (off) dark += slice; else if (dim) dimmed += slice; else bright += slice;
  if (st.playing) playing += slice;
  doze += dozed;

  if (now - lastPrint < DUTY_REPORT_MS) return;
  unsigned long span = now - lastPrint;
  if (span == 0) return;
  unsigned long draws = uiDrawCount();
  Serial.printf("[duty] up=%lus on=%lu%% dim=%lu%% off=%lu%% play=%lu%% draws=%lu doze=%lu%% ble=%s scr=%d\n",
                now / 1000, bright * 100 / span, dimmed * 100 / span, dark * 100 / span,
                playing * 100 / span, draws - drawsAt, doze * 100 / span,
                bleTierName(), (int)screen);
  bright = dimmed = dark = playing = doze = 0;
  drawsAt = draws;
  lastPrint = now;
#endif
}

void loop() {
  handleTouch();
  batteryUpdate();
  bleUpdate();
  bleProcessData();   // lists the phone sent, applied here rather than on the radio task
  stepsUpdate();

  AppState st = stateGet();
  unsigned long now = millis();
  Command c;
  while (receiveCommand(c, 0)) {
    if (c == CMD_RING) { soundRing(RING_MS); ringStart = now; markActivity(); }
    else if (c == CMD_RING_STOP) soundRingStop();
    else if (c == CMD_NIGHT_LIGHT) startNightLight();
    else if (c == CMD_SOS_SENT) { if (alert == AL_SOS) { sosStage = 1; sosStageAt = now; } }
    else if (c == CMD_SOS_FAILED) { if (alert == AL_SOS) { sosStage = 2; sosStageAt = now; } }
    else dispatchCommand(c);
  }

  // Ring my clip: "Here I am!" over everything but a pairing PIN, until a tap stops it.
  if (soundRinging() && !st.blePasskey) {
    lastActivity = now;
    uiSetContrast(settings.brightness);
    static unsigned long lastRingDraw = 0;
    if (!ringShown || now - lastRingDraw >= 80) { uiRing(now - ringStart); lastRingDraw = now; }
    ringShown = true;
    delay(5);
    return;
  }
  if (ringShown) {   // put back whatever was under it
    ringShown = false;
    forceRedraw = true;
    greetShown = -1;
    menuRedraw();
  }
  if (st.playing || st.blePasskey) lastActivity = now;
  if (st.playing) lastPlayingAt = now;
  // Nothing playing and no touch for a while: a slower Bluetooth connection (config.h).
  bleSetTier(screenIsOff ? BLE_TIER_OFF
                         : (now - lastActivity > BLE_IDLE_AFTER_MS ? BLE_TIER_IDLE : BLE_TIER_FAST));
  // Clip-to-clip hello: have a look around now and then while nothing else is going on.
  peersUpdate(!st.playing && !menuActive() && alert == AL_NONE && !holdShowing);
  checkLeftBehind(st);
  checkThingsToSay(st);

  // Holding the pad: the meter says what letting go will do.
  if (holdShowing && !st.blePasskey) {
    lastActivity = now;
    uiSetContrast(settings.brightness);
    uiHold(now - pressStart);
    delay(5);
    return;
  }
  if (runAlert(st)) return;   // a reminder, a note, SOS, the night light...

  // Greeting screens stay until tapped. Bluetooth keeps running underneath; only a
  // pairing PIN is allowed to cover them (the phone needs to see it).
  if (greetStage < GREET_DONE && !st.blePasskey) {
    if (greetShown != greetStage) {
      if (greetShown == 0 && greetStage == 1) {   // the paw takes the cap off
        soundPlay(SND_HAT_POP);
        uiGreetingHatOff();
      }
      greetShown = greetStage;
      uiSetContrast(settings.brightness);
      uiGreeting(greetStage);
      if (greetSounded != greetStage) {   // each screen's tune once (not on a redraw)
        soundPlay(greetStage == 0 ? SND_BIRTHDAY : SND_FROM);
        greetSounded = greetStage;
      }
    }
    if (batteryCritical()) enterDeepSleep("Battery low", "Charge or switch off");
    unsigned long greetSleepMs = settings.sleepAfterMin * 60000UL;
    if (greetSleepMs > 0 && !st.playing && now - lastActivity > greetSleepMs) {
      enterDeepSleep("Sleeping...", "Tap to wake");
    }
    delay(5);
    return;
  }
  greetShown = -1;   // a PIN covered the greeting: draw it again afterwards

  // The menu draws its own screens. A pairing PIN or a firmware update still shows over it.
  if (menuActive() && !st.blePasskey) {
    uiSetContrast(settings.brightness);
    handleMenu(menuLoop(st));
    lastActivity = now;   // no sleep while the menu is open; it closes itself after MENU_TIMEOUT_MS
    if (batteryCritical()) enterDeepSleep("Battery low", "Charge or switch off");
    delay(5);
    return;
  }

  Screen screen = pickScreen(st);
  bool changed = screen != lastScreen || forceRedraw;
  forceRedraw = false;
  if (changed) {
    lastScreen = screen;
    idleScreenSince = now;
  }

  // A hungry panda chirps now and then; a low battery beeps once.
  if (screen == SCR_PANDA && petHungry()) {
    uint32_t t = (uint32_t)time(nullptr);
    if (t - hungryChirpAt >= SOUND_HUNGRY_EVERY_MIN * 60UL) { soundPlay(SND_HUNGRY); hungryChirpAt = t; }
  }
  int pct = batteryPercent();
  if (pct >= 0 && !batteryOnUsb()) {
    if (pct <= BATT_WARN_PERCENT && !battWarned) { soundPlay(SND_BATT_WARN); stateToast("Battery low"); battWarned = true; }
    else if (pct > BATT_WARN_PERCENT + 5) battWarned = false;
  }

  // Dim a screen that has sat still for a while, and switch it off SCREEN_OFF_SEC later.
  // This used to apply to the idle panda only, so an unpaired clip sat on "Set me up!" at
  // full brightness with a 200 Hz loop for ten minutes. A screen is "still" unless a song
  // is actually playing (progress bar, scrolling) or the clip is ringing; the pairing PIN
  // stays bright because you are reading it off the screen.
  bool animating = (screen == SCR_NOW_PLAYING && st.playing) || soundRinging();
  bool dimmable = !animating && screen != SCR_PASSKEY;
  bool dim = dimmable && settings.dimAfterSec > 0 && now - idleScreenSince > settings.dimAfterSec * 1000UL;
  bool off = dim && SCREEN_OFF_SEC > 0 &&
             now - idleScreenSince > (settings.dimAfterSec + SCREEN_OFF_SEC) * 1000UL;
  if (off) {
    uiOff();
  } else {
    uiSetContrast(dim ? DIM_BRIGHTNESS : settings.brightness);
    uiPandaRest(dim);   // dimmed: stop animating (no redraws) until something happens
    uiRender(screen, st, changed || screenIsOff);   // coming back on: draw it now
  }
  screenIsOff = off;

  // Even asleep the board draws a little, so a flat clip left on keeps draining the
  // LiPo: the message asks for the switch to be turned off.
  if (batteryCritical()) enterDeepSleep("Battery low", "Charge or switch off");

  // Sleep when nothing has played for a while, even with the phone connected: the app
  // reconnects by itself a second or two after a tap wakes the clip.
  unsigned long sleepMs = (screen == SCR_SETUP) ? SETUP_SLEEP_MS : settings.sleepAfterMin * 60000UL;
  if (sleepMs > 0 && !st.playing && !st.blePasskey && now - lastActivity > sleepMs) {
    enterDeepSleep("Sleeping...", "Tap to wake");
  }
  // Leave the CPU to the Bluetooth task. Dimmed or off, nothing on the screen moves, so
  // the loop dozes longer: a touch (interrupt) or LOOP_IDLE_MS wakes it. `dim` already
  // excludes a playing song and a ringing clip.
  unsigned long waited = 5;
  if (dim) {
    unsigned long t0 = millis();
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(LOOP_IDLE_MS));
    waited = millis() - t0;
  } else {
    delay(5);
  }
  dutyReport(now, screen, st, dim, off, waited);
}
