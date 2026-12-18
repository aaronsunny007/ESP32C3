/*
 * ESP32-C3 "Now Playing" Bag Clip — firmware v3 (Bluetooth only)
 *
 * The clip talks to your phone over Bluetooth LE only. The Bag Clip Android app
 * (phone-app/) reads what's playing on the phone (Spotify or any music app) and sends
 * title, artist, next up, progress and album art; taps on the clip go back to the app,
 * which plays/pauses/skips on the phone. No Wi-Fi, no hotspot, no Spotify keys.
 * Optional Wi-Fi mode (WIFI_MODE 1 in config.h) adds OTA updates and a web page.
 * See PROJECT.md for wiring, libraries and the app.
 *
 * Board:     ESP32C3 Dev Module, USB CDC On Boot: Enabled,
 *            Partition Scheme: Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)
 * Libraries: Adafruit SSD1306, Adafruit GFX Library, NimBLE-Arduino 2.x
 *            (Wi-Fi mode also: ArduinoJson 7.x, TJpg_Decoder)
 *
 * Touch pad (TTP223 on GPIO3):
 *   1 tap -> play / pause    2 taps -> next    3 taps -> previous
 *   (on the idle panda, 1 tap pets it; a paused song starts again too)
 *   hold 1.5 s -> the menu: Music player, Panda run, Feed panda, Reminders, Motivation,
 *                 Show greeting, Brightness, Info, Power off, Exit (menu.cpp). In the menu a tap moves
 *                 to the next item, a hold chooses it; inside an item a hold goes back.
 *   tap while asleep -> wake
 *   Sounds (piezo buzzer on GPIO10, sound.cpp): taps, menu, Panda run, the panda's moods,
 *   the birthday tune, low battery. Menu -> Sound: Off / Low / High. The app's
 *   "Ring my clip" makes it ring until the pad is tapped.
 *   at switch-on: greeting screens ("Happy birthday Kusuma." with the cap on -> the paw takes
 *   the cap off -> "From your lovely panda"); GREETING_ENABLED in config.h
 *   one tap each, then the clip works as above
 */

#include "esp_sleep.h"
#include "config.h"
#include "settings.h"
#include "state.h"
#include "battery.h"
#include "ui.h"
#include "ble_link.h"
#include "wifi_link.h"
#include "menu.h"
#include "pet.h"
#include "sound.h"
#include "reminders.h"

// The longest deep sleep for a reminder that is still far off: the clip wakes, looks at the
// list again and goes back to sleep if nothing is due.
static const uint64_t REMINDER_MAX_SLEEP_US = 86400ULL * 1000000ULL;
#include <time.h>

static unsigned long lastActivity = 0, idleScreenSince = 0, lastPlayingAt = 0, infoUntil = 0;
static unsigned long pressStart = 0, lastTapTime = 0;
static int tapCount = 0;
static bool lastTouch = false, longFired = false, ignoreUntilRelease = false;
static bool pressTaken = false;      // the dino game used this press as a jump: not a tap
static Screen lastScreen = SCR_PANDA;

// Power-on greeting, one tap per screen: 0 = birthday, 1 = "from your panda", 2 = done.
// Kept in RTC memory, so it survives deep sleep (a tap wakes it on the same screen) and
// starts again from the first screen only when the clip is switched off and on.
#define GREET_DONE 2
RTC_DATA_ATTR static uint8_t greetStage = GREETING_ENABLED ? 0 : GREET_DONE;
static int8_t greetShown = -1;        // which greeting screen is on the OLED right now
static bool forceRedraw = false;      // repaint the normal screen once the greeting ends
static unsigned long greetSince = 0;  // when the current greeting screen appeared (GREET_AUTO_NEXT_MS)
static unsigned long ignoreSince = 0; // when ignoreUntilRelease was set at boot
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
static bool reminderShown = false;    // a reminder from the app is on the screen
RTC_DATA_ATTR static uint32_t hungryChirpAt = 0;   // clock seconds of the last hungry chirp
RTC_DATA_ATTR static bool battWarned = false;

static void markActivity() {
  lastActivity = millis();
  idleScreenSince = millis();   // also undims the screen
}

// Next greeting screen (a tap, a hold, or GREET_AUTO_NEXT_MS with no touch at all).
static void greetNext() {
  if (greetStage == 1) soundPlay(SND_TAP);   // (0 -> 1 has the cap-off sound)
  greetStage++;
  if (greetStage == GREET_DONE) forceRedraw = true;
  tapCount = 0;
  greetSince = millis();
  markActivity();
}

// Deep sleep until the pad is tapped. If the pad is still pressed (a finger, or the bag
// squashing it), a "wake when pressed" would fire at once and loop, so instead the clip
// checks again every STUCK_PAD_RECHECK_S seconds until the pad is free.
static void sleepNow() {
  detachInterrupt(TOUCH_PIN);
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  // The timer wakes the clip for the next reminder (the clock keeps counting in deep sleep)
  // and, if the pad is still pressed, for the recheck.
  const bool stuck = digitalRead(TOUCH_PIN) == HIGH;
  bool haveTimer = false;
  uint64_t timerUs = 0;
  if (stuck) { timerUs = STUCK_PAD_RECHECK_S * 1000000ULL; haveTimer = true; }
  const uint32_t next = remindersNextAt();
  if (next && clockValid()) {
    const uint32_t now = (uint32_t)time(nullptr);
    uint64_t us = next > now ? (uint64_t)(next - now) * 1000000ULL : 1000000ULL;
    if (us > REMINDER_MAX_SLEEP_US) us = REMINDER_MAX_SLEEP_US;
    if (!haveTimer || us < timerUs) { timerUs = us; haveTimer = true; }
  }
  if (haveTimer) esp_sleep_enable_timer_wakeup(timerUs);
  if (!stuck) esp_deep_sleep_enable_gpio_wakeup(1ULL << TOUCH_PIN, ESP_GPIO_WAKEUP_GPIO_HIGH);
  esp_deep_sleep_start();
}

static void enterDeepSleep(const char *line1, const char *line2) {
  bool battLow = strcmp(line1, "Battery low") == 0;
  if (battLow) soundPlay(SND_BATT_LOW);
  else if (strcmp(line1, "Power off") == 0) soundPlay(SND_POWER_OFF);
  uiSetContrast(settings.brightness);
  uiMessage(line1, line2);
  delay(battLow ? 4000 : 1200);
  uiOff();
  soundStop();

  // Give a finger on the pad a moment to lift.
  unsigned long t0 = millis();
  while (digitalRead(TOUCH_PIN) == HIGH && millis() - t0 < 3000) delay(10);

  wifiLinkOff();
  sleepNow();
}

// A play control from the touch pad, the phone page or the web page.
static void dispatchCommand(Command c) {
  AppState st = stateGet();
  bool viaPhone = bleSendToPhone(c);
#if WIFI_MODE
  bool viaSpotify = !viaPhone && st.spotifyDirect && st.wifi == NET_CONNECTED;
  if (viaSpotify) sendNetCommand(c == CMD_TOGGLE ? (st.playing ? CMD_PAUSE : CMD_PLAY) : c);
#else
  const bool viaSpotify = false;
#endif
  if (!viaPhone && !viaSpotify) {
    stateToast(st.bleConnected ? "Open the Bag Clip app" : "Phone not connected");
    return;
  }
  if (c == CMD_TOGGLE || c == CMD_PLAY || c == CMD_PAUSE) {
    // Flip the icon straight away; the phone (or Spotify) confirms it a moment later.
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

// Does what the menu asked for after a touch or a timeout.
static void handleMenu(MenuAction a) {
  switch (a) {
    case MENU_CLOSED: forceRedraw = true; break;
    case MENU_SEND: tapSound(menuCommand()); sendCommand(menuCommand()); break;
    case MENU_GREETING: greetStage = 0; greetShown = -1; greetSounded = -1; break;   // the loop draws it again
    case MENU_INFO: infoUntil = millis() + INFO_SCREEN_MS; forceRedraw = true; break;
    case MENU_POWER_OFF: enterDeepSleep("Power off", "Tap to turn on"); break;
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
    // A pad that is still high after 3 s isn't a finger lifting: stop waiting for it.
    if (!down || now - ignoreSince > 3000) ignoreUntilRelease = false;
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
  if (down && !lastTouch && remindersAlertActive()) {   // a reminder is on the screen: a tap clears it
    remindersDismiss();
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
    markActivity();
    if (menuActive() && menuTakesPress()) { menuPress(); pressTaken = true; }   // the dino jumps at once
  }
  if (down && !longFired && now - pressStart > LONG_PRESS_MS) {
    longFired = true;
    tapCount = 0;
    if (greetStage < GREET_DONE) {
      greetNext();   // a hold moves the greeting on too
    } else if (menuActive()) {
      handleMenu(menuHold());
    } else {
      menuOpen();
    }
  }
  if (!down && lastTouch && !longFired && !pressTaken && now - pressStart > 30) {   // 30 ms debounce
    tapCount++;
    lastTapTime = now;
    Serial.println("tap");
  }
  lastTouch = down;

  if (tapCount > 0 && !down && now - lastTapTime > TAP_WINDOW_MS) {
    if (greetStage < GREET_DONE) {   // during the greeting a tap only moves to the next screen
      greetNext();
      return;
    }
    if (menuActive()) {
      handleMenu(menuTaps(tapCount));
    } else if (tapCount == 1 && lastScreen == SCR_PANDA) {
      // One tap on the idle panda pets it (it giggles); a paused song also starts again.
      // To start music when nothing is loaded: menu -> Music player -> tap.
      petPat();
      soundPlay(SND_GIGGLE);
      forceRedraw = true;
      if (stateGet().hasTrack) sendCommand(CMD_TOGGLE);
    } else {
      Command c = tapCount == 1 ? CMD_TOGGLE : tapCount == 2 ? CMD_NEXT : CMD_PREV;
      tapSound(c);
      sendCommand(c);
    }
    tapCount = 0;
    markActivity();
  }
}

static Screen pickScreen(const AppState &st) {
  unsigned long now = millis();
  if (st.otaActive) return SCR_OTA;
  if (st.blePasskey) return SCR_PASSKEY;
  if ((long)(infoUntil - now) > 0) return SCR_INFO;
  if (st.playing) return SCR_NOW_PLAYING;
  if (st.hasTrack && lastPlayingAt && now - lastPlayingAt < PAUSED_TO_PANDA_MS) return SCR_NOW_PLAYING;
#if WIFI_MODE
  // Reading Spotify directly (the app isn't linked): show Wi-Fi / Spotify trouble.
  if (st.spotifyDirect && !st.appLinked && !st.hasTrack) {
    if (st.wifi == NET_NEED_SETUP) return SCR_SETUP;
    if (st.wifi == NET_FAILED) return SCR_NO_WIFI;
    if (st.wifi == NET_CONNECTING) return SCR_CONNECTING;
    if (st.spotify == SPOT_AUTH_FAILED || st.spotify == SPOT_ERROR) return SCR_SPOTIFY_ERROR;
  }
#endif
  if (!st.bleConnected && !bleHasBonds()) return SCR_SETUP;   // never paired: show how
  return SCR_PANDA;
}

void setup() {
#if !WIFI_MODE
  setCpuFrequencyMhz(CPU_MHZ_BLE_ONLY);
#endif
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT_PULLDOWN);   // reads "not touched" if the TTP223 isn't wired yet
  remindersBegin();                     // before the timer check: it needs the list for the next wake
  // Woken by the timer: either a reminder is due (show it), or the pad was stuck down when we
  // went to sleep and is checked again (the screen stays off). Anything else: back to sleep.
  const bool wokeFromTimer = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER;
  if (wokeFromTimer && !remindersDue()) sleepNow();
  bool wokeFromTouch = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO;
  ignoreUntilRelease = digitalRead(TOUCH_PIN) == HIGH;
  ignoreSince = millis();
  Serial.printf("GPIO3 at boot: %d (should be 0 when the pad isn't touched)\n", digitalRead(TOUCH_PIN));

  settingsBegin();
  soundBegin();
  petBegin();
  stateBegin();
  uiBegin();
  // Switched on: start from the top. A timer wake (a reminder) carries on where it was.
  if (!wokeFromTouch && !wokeFromTimer) greetStage = GREETING_ENABLED ? 0 : GREET_DONE;
  if (greetStage < GREET_DONE) {
    uiGreeting(greetStage);
    greetShown = greetStage;
    if (greetStage == 0) soundPlay(SND_BIRTHDAY);
    greetSounded = greetStage;
    greetSince = millis();
  } else {
    uiMessage(wokeFromTouch ? "Waking up..." : "Bag Clip", "v" FW_VERSION);
  }

  batteryBegin();
  if (batteryPresent() && !batteryOnUsb() && batteryMv() < BATT_CRITICAL_MV) {
    enterDeepSleep("Battery low", "Charge or switch off");
  }

  bleBegin();
  wifiLinkBegin();
  loopTask = xTaskGetCurrentTaskHandle();
  attachInterrupt(TOUCH_PIN, touchIsr, RISING);
  markActivity();
}

void loop() {
  handleTouch();
  batteryUpdate();
  bleUpdate();
  wifiLinkLoop();
  remindersCheck();   // applies a new list from the app, and starts a reminder when one is due

  AppState st = stateGet();
  unsigned long now = millis();
  Command c;
  while (receiveCommand(c, 0)) {
    if (c == CMD_RING) { soundRing(RING_MS); ringStart = now; markActivity(); }
    else if (c == CMD_RING_STOP) soundRingStop();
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
  // A reminder is due: its message stays on the screen until the pad is tapped (or a minute
  // passes, see reminders.cpp). Like a ring, it keeps the clip awake while it shows.
  if (remindersAlertActive() && !st.blePasskey) {
    lastActivity = now;
    uiSetContrast(settings.brightness);
    uiReminder(remindersAlert().text, remindersAlert().at);
    reminderShown = true;
    delay(20);
    return;
  }
  if (reminderShown) {   // the reminder is gone: put back whatever was under it
    reminderShown = false;
    forceRedraw = true;
    greetShown = -1;
    menuRedraw();
  }
  if (ringShown) {   // put back whatever was under it
    ringShown = false;
    forceRedraw = true;
    greetShown = -1;
    menuRedraw();
  }
  if (st.playing || st.otaActive || st.blePasskey) lastActivity = now;
  if (st.playing) lastPlayingAt = now;
  // Nothing playing and no touch for a while: a slower Bluetooth connection (config.h).
  bleSetIdle(now - lastActivity > BLE_IDLE_AFTER_MS);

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
      greetSince = millis();
      if (greetSounded != greetStage) {   // each screen's tune once (not on a redraw)
        soundPlay(greetStage == 0 ? SND_BIRTHDAY : SND_FROM);
        greetSounded = greetStage;
      }
    }
    // No tap needed: move on by itself after GREET_AUTO_NEXT_MS.
    if (GREET_AUTO_NEXT_MS > 0 && greetShown == greetStage && millis() - greetSince > GREET_AUTO_NEXT_MS) {
      greetNext();
      delay(5);
      return;
    }
    if (batteryCritical()) enterDeepSleep("Battery low", "Charge or switch off");
    unsigned long greetSleepMs = settings.sleepAfterMin * 60000UL;
    if (greetSleepMs > 0 && !st.playing && !st.otaActive && now - lastActivity > greetSleepMs) {
      enterDeepSleep("Sleeping...", "Tap to wake");
    }
    delay(5);
    return;
  }
  greetShown = -1;   // a PIN covered the greeting: draw it again afterwards

  // The menu draws its own screens. A pairing PIN or a firmware update still shows over it.
  if (menuActive() && !st.blePasskey && !st.otaActive) {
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

  // Dim the idle panda after a few seconds, and switch the screen off SCREEN_OFF_SEC
  // later; anything else is shown at full brightness.
  bool dim = screen == SCR_PANDA && settings.dimAfterSec > 0 && now - idleScreenSince > settings.dimAfterSec * 1000UL;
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
  if (sleepMs > 0 && !st.playing && !st.otaActive && !st.blePasskey && now - lastActivity > sleepMs) {
    enterDeepSleep("Sleeping...", "Tap to wake");
  }
  // Leave the CPU to the Bluetooth (and network) tasks. Dimmed or off, nothing on the
  // screen moves, so the loop dozes longer: a touch (interrupt) or LOOP_IDLE_MS wakes it.
  if (dim && !st.playing && !soundRinging()) ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(LOOP_IDLE_MS));
  else delay(5);
}
