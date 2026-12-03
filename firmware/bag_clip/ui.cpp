#include "ui.h"
#include <time.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include "config.h"
#if OLED_TYPE == OLED_SH1106
#include <Adafruit_SH110X.h>
#define SSD1306_WHITE SH110X_WHITE   // the drawing code below uses the SSD1306 colour names
#define SSD1306_BLACK SH110X_BLACK
#else
#include <Adafruit_SSD1306.h>
#endif
#include "battery.h"
#include "settings.h"
#include "panda_anim.h"
#include "greeting_img.h"
#include "music_img.h"
#include "mood_img.h"
#include "outfit_img.h"
#include "pet.h"
#include "reminders.h"
#include "habits.h"
#include "cards.h"
#include "notes.h"
#include "steps.h"
#include "stack.h"
#include "sound.h"
#define STR_(x) #x
#define STR(x) STR_(x)
#include "ble_link.h"
#if WIFI_MODE
#include <WiFi.h>
#endif

// 100 kHz I2C: reliable over breadboard jumper wires. A full frame takes ~90 ms.
#if OLED_TYPE == OLED_SH1106
static Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1, 100000UL, 100000UL);
#else
static Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1, 100000UL, 100000UL);
#endif
static unsigned long lastFrame = 0;
static uint32_t shownTrackVersion = 0;
static unsigned long scrollStart = 0;

static const unsigned long SCROLL_PAUSE_MS = 1500;   // hold the start of a long title this long
static const int SCROLL_GAP_PX = 30;                 // gap before the title repeats
static const uint8_t SCROLL_PX_PER_S[] = {0, 12, 20, 30, 42, 60};

// ---------- 7x7 icons ----------
static const uint8_t ICON_PLAY[]  PROGMEM = {0x40, 0x60, 0x70, 0x78, 0x70, 0x60, 0x40};
static const uint8_t ICON_PAUSE[] PROGMEM = {0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C};
static const uint8_t ICON_BT[]    PROGMEM = {0x30, 0x28, 0xA8, 0x70, 0xA8, 0x28, 0x30};
static const uint8_t ICON_NOTE[]  PROGMEM = {0x1E, 0x12, 0x12, 0x12, 0x76, 0xF6, 0x60};
static const uint8_t ICON_HEART[] PROGMEM = {0x6C, 0xFE, 0xFE, 0x7C, 0x38, 0x10, 0x00};
static const uint8_t ICON_DROP[]  PROGMEM = {0x10, 0x10, 0x38, 0x7C, 0x7C, 0x7C, 0x38};   // water
static const uint8_t ICON_PILL[]  PROGMEM = {0x00, 0x3C, 0x7E, 0x7E, 0x7E, 0x3C, 0x00};   // medicine
static const uint8_t ICON_BOOK[]  PROGMEM = {0x7C, 0x44, 0x7C, 0x44, 0x7C, 0x44, 0x7C};   // class / revision
static const uint8_t ICON_BODY[]  PROGMEM = {0x38, 0x38, 0xFE, 0x38, 0x38, 0x6C, 0x44};   // stretch
static const uint8_t ICON_MOON[]  PROGMEM = {0x3C, 0x7E, 0x1E, 0x0E, 0x1E, 0x7E, 0x3C};   // bedtime
static const uint8_t ICON_BELL[]  PROGMEM = {0x10, 0x38, 0x7C, 0x7C, 0xFE, 0x00, 0x10};   // any other reminder
static const uint8_t ICON_FOOT[]  PROGMEM = {0x38, 0x7C, 0x7C, 0x38, 0x00, 0x6C, 0x6C};   // steps
static const uint8_t ICON_TICK[]  PROGMEM = {0x00, 0x02, 0x06, 0x8C, 0xD8, 0x70, 0x20};   // done

// Drawn in code over the panda picture; the pictures themselves are at the end of this file.
static void drawOutfit(int x0, int y0, Outfit o);
static void drawHeadphones(int x0, int y0);
static void drawSunglasses(int x0, int y0);
static void drawUmbrella(int x0, int y0);
static bool weatherFresh(const AppState &st);
static bool weatherWet(const AppState &st);

// Try display.begin() once. Split out so the failure path can retry it.
static bool oledBegin() {
#if OLED_TYPE == OLED_SH1106
  return display.begin(OLED_ADDR, true);
#else
  return display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
#endif
}

bool uiBegin() {
  delay(300);                 // let the panel's own power-on reset finish
  Wire.begin(OLED_SDA, OLED_SCL);
  if (!oledBegin()) {
    // Say what is actually on the bus, so "no power / open wire" can be told
    // apart from "the panel is there but begin() did not take".
    Serial.printf("OLED not found at 0x%02X. Scanning the bus...\n", OLED_ADDR);
    int found = 0;
    for (uint8_t a = 1; a < 127; a++) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() == 0) { Serial.printf("  I2C device at 0x%02X\n", a); found++; }
    }
    if (found == 0) {
      Serial.println("  nothing answered -> no power at the panel, or SDA/SCL/GND open");
      return false;
    }
    Serial.println("  the panel IS on the bus -> retrying begin()");
    delay(100);
    if (!oledBegin()) {
      Serial.println("  second begin() failed too -> check OLED_TYPE in config.h");
      return false;
    }
    Serial.println("  second begin() worked");
  }
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);
  display.cp437(true);
  uiSetContrast(settings.brightness);
  return true;
}

void uiSetContrast(uint8_t contrast) {
  static int current = -1;
  if (current == contrast) return;
  current = contrast;
#if OLED_TYPE == OLED_SH1106
  display.oled_command(0x81);        // set contrast (same command number on both chips)
  display.oled_command(contrast);
#else
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(contrast);
#endif
}

static bool screenOn = true;
static void screenCommand(uint8_t c) {
#if OLED_TYPE == OLED_SH1106
  display.oled_command(c);
#else
  display.ssd1306_command(c);
#endif
}
void uiOff() {
  if (!screenOn) return;
  screenCommand(0xAE);   // display off (same command on both chips): ~0 mA instead of several
  screenOn = false;
}

// Sends the picture to the screen, but only if it changed: most frames of a paused or
// idle screen are identical, and each send keeps the I2C bus busy for ~23 ms. The screen
// keeps the last picture in its own memory, so skipping is invisible. Also switches the
// screen back on after uiOff().
static uint32_t shownHash = 0;
static bool shownValid = false;
static void show() {
  if (!screenOn) { screenCommand(0xAF); screenOn = true; }
  const uint8_t *p = display.getBuffer();
  uint32_t h = 2166136261u;   // FNV-1a over the 1 KB frame buffer: ~10 us
  for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT / 8; i++) h = (h ^ p[i]) * 16777619u;
  if (shownValid && h == shownHash) return;
  shownHash = h;
  shownValid = true;
  display.display();
}

static void centered(const char *s, int y, int size = 1) {
  display.setTextSize(size);
  int w = strlen(s) * 6 * size;
  display.setCursor(max(0, (SCREEN_WIDTH - w) / 2), y);
  display.print(s);
  display.setTextSize(1);
}

void uiMessage(const char *l1, const char *l2, const char *l3) {
  display.clearDisplay();
  int lines = 1 + (l2 ? 1 : 0) + (l3 ? 1 : 0);
  int y = (SCREEN_HEIGHT - lines * 12) / 2;
  centered(l1, y);
  if (l2) centered(l2, y + 12);
  if (l3) centered(l3, y + 24);
  show();
}

// Power-on greeting: 0 = "Happy birthday Kusuma." (panda in its cap), 1 = "From your lovely panda".
// The pictures and the animation come from tools/make_oled_panda.py (greeting_img.h):
// change the text or the animation there, not here.
void uiGreeting(uint8_t stage) {
  display.clearDisplay();
  display.drawBitmap(0, 0, stage == 0 ? GREET_BDAY : GREET_FROM, GREET_BDAY_W, GREET_BDAY_H, SSD1306_WHITE);
  show();
}

// Between the two screens: the panda's paw takes the cap off (about 1.2 s). Only the
// panda's square is redrawn; screen 1's text stays until screen 2 replaces it.
void uiGreetingHatOff() {
  for (uint8_t i = 0; i < GREET_ANIM_COUNT; i++) {
    display.fillRect(0, 0, GREET_ANIM_W, GREET_ANIM_H, SSD1306_BLACK);
    display.drawBitmap(0, 0, GREET_ANIM_DATA[i], GREET_ANIM_W, GREET_ANIM_H, SSD1306_WHITE);
    show();
    delay(pgm_read_word(&GREET_ANIM_MS[i]));
  }
}

// ---------- small pieces ----------
static void formatTime(long ms, char *out, size_t len) {
  long s = max(0L, ms / 1000);
  if (s >= 3600) snprintf(out, len, "%ld:%02ld:%02ld", s / 3600, (s / 60) % 60, s % 60);
  else snprintf(out, len, "%ld:%02ld", s / 60, s % 60);
}

static void drawBattery(int xRight, int y) {
  int pct = batteryPercent();
  if (pct < 0) return;                         // no divider fitted (USB bench test)
  int x = xRight - 13;
  display.drawRect(x, y, 12, 7, SSD1306_WHITE);
  display.fillRect(x + 12, y + 2, 1, 3, SSD1306_WHITE);
  char txt[6];
  if (batteryOnUsb()) {
    // lightning bolt instead of a level
    display.drawLine(x + 7, y + 1, x + 4, y + 3, SSD1306_WHITE);
    display.drawLine(x + 4, y + 3, x + 7, y + 3, SSD1306_WHITE);
    display.drawLine(x + 7, y + 3, x + 4, y + 5, SSD1306_WHITE);
    strcpy(txt, "USB");
  } else {
    int fill = (pct * 8 + 50) / 100;
    if (fill) display.fillRect(x + 2, y + 2, fill, 3, SSD1306_WHITE);
    snprintf(txt, sizeof(txt), "%d%%", pct);
  }
  display.setCursor(x - 2 - strlen(txt) * 6, y);
  display.print(txt);
}

#if WIFI_MODE
static void drawWifi(int x, int y, bool connected) {
  int rssi = connected ? WiFi.RSSI() : -100;
  int bars = rssi > -60 ? 3 : rssi > -70 ? 2 : rssi > -82 ? 1 : 0;
  for (int i = 0; i < 3; i++) {
    int h = 2 + i * 2;
    if (i < bars) display.fillRect(x + i * 3, y + 7 - h, 2, h, SSD1306_WHITE);
    else display.drawPixel(x + i * 3, y + 6, SSD1306_WHITE);
  }
  if (!connected) {                            // small x
    display.drawLine(x + 6, y, x + 8, y + 2, SSD1306_WHITE);
    display.drawLine(x + 8, y, x + 6, y + 2, SSD1306_WHITE);
  }
}
#endif

// Bluetooth rune; a small x next to it while the phone isn't connected.
static void drawBt(int x, int y, bool connected) {
  display.drawBitmap(x, y, ICON_BT, 7, 7, SSD1306_WHITE);
  if (!connected) {
    display.drawLine(x + 7, y, x + 9, y + 2, SSD1306_WHITE);
    display.drawLine(x + 9, y, x + 7, y + 2, SSD1306_WHITE);
  }
}

static void drawPhoneBattery(int x, int y, int pct) {   // tiny phone outline + %
  if (pct < 0) return;
  display.drawRect(x, y, 5, 7, SSD1306_WHITE);
  display.drawPixel(x + 2, y + 5, SSD1306_WHITE);
  display.setCursor(x + 7, y);
  display.print(pct);
  display.print('%');
}

static void drawStatusBar(const AppState &st) {
  display.drawBitmap(0, 0, st.playing ? ICON_PLAY : ICON_PAUSE, 7, 7, SSD1306_WHITE);
  drawBt(11, 0, st.bleConnected);
#if WIFI_MODE
  drawWifi(24, 0, st.wifi == NET_CONNECTED);
#endif
  drawBattery(SCREEN_WIDTH, 0);
}

// Draws text from x0 to the right edge; scrolls it (time-based, so speed stays even
// however long a frame takes) when it doesn't fit.
static void drawMarquee(const char *text, int x0, int y, int speedPx) {
  int w = strlen(text) * 6;
  int area = SCREEN_WIDTH - x0;
  if (w <= area || speedPx <= 0) {
    display.setCursor(x0, y);
    display.print(text);
    return;
  }
  int loopPx = w + SCROLL_GAP_PX;
  unsigned long scrollMs = (unsigned long)loopPx * 1000UL / speedPx;
  unsigned long t = (millis() - scrollStart) % (SCROLL_PAUSE_MS + scrollMs);
  int off = t < SCROLL_PAUSE_MS ? 0 : (int)((t - SCROLL_PAUSE_MS) * speedPx / 1000UL);
  display.setCursor(x0 - off, y);
  display.print(text);
  display.setCursor(x0 - off + loopPx, y);   // second copy for a seamless loop
  display.print(text);
}

// ---------- screens ----------
static void drawNowPlaying(const AppState &st) {
  if (st.trackVersion != shownTrackVersion) {
    shownTrackVersion = st.trackVersion;
    scrollStart = millis();
  }
  int speed = SCROLL_PX_PER_S[constrain(settings.scrollSpeed, 1, 5)];
  // Left: the album cover, or the panda in headphones (dancing while the song plays). With
  // a cover, the panda takes over for DANCE_FOR_S seconds every DANCE_EVERY_S.
  bool art = settings.showArt && st.artValid;
  bool dance = !art || (st.playing && (millis() / 1000) % DANCE_EVERY_S >= DANCE_EVERY_S - DANCE_FOR_S);
  int x0 = ART_SIZE + 4;

  drawMarquee(st.title, x0, 11, speed);
  drawMarquee(st.artist, x0, 22, speed);
  if (st.nextTitle[0]) {
    char next[104];
    snprintf(next, sizeof(next), "\x10 %s", st.nextTitle);   // cp437 right-pointing triangle
    drawMarquee(next, x0, 33, speed);
  }
  // Mask the scrolled text where the picture goes, then draw the picture.
  display.fillRect(0, 9, x0, 34, SSD1306_BLACK);
  if (!dance) {
    display.drawBitmap(0, 10, st.art, ART_SIZE, ART_SIZE, SSD1306_WHITE);
  } else if (st.playing) {                     // dance: sway side to side, bob, a note pops up
    unsigned long beat = millis() / 300;
    static const int8_t SWAY[4] = {0, 1, 0, -1};
    display.drawBitmap(1 + SWAY[beat % 4], 10 + (int)(beat % 2), MUSIC_PANDA_VIBE, MUSIC_PANDA_VIBE_W, MUSIC_PANDA_VIBE_H, SSD1306_WHITE);
    if (beat % 4 < 2) display.drawBitmap(27, 9 + (int)(beat % 2), ICON_NOTE, 7, 7, SSD1306_WHITE);
  } else {
    display.drawBitmap(1, 10, MUSIC_PANDA_WAIT, MUSIC_PANDA_VIBE_W, MUSIC_PANDA_VIBE_H, SSD1306_WHITE);
  }
  drawStatusBar(st);   // drawn last so long text never covers it

  // Progress: interpolated between polls so the bar and clock tick every second.
  // A length of 0 means the app doesn't know it (live streams, some podcasts): the
  // clock still counts up, the total shows "--:--" and the bar stays empty.
  bool knownLength = st.durationMs > 1;
  long shown = st.progressMs;
  if (st.playing) shown += (long)(millis() - st.progressStamp);
  shown = knownLength ? constrain(shown, 0L, st.durationMs) : max(0L, shown);
  char el[10], tot[10];
  formatTime(shown, el, sizeof(el));
  if (knownLength) formatTime(st.durationMs, tot, sizeof(tot));
  else strlcpy(tot, "--:--", sizeof(tot));
  display.fillRect(0, 45, SCREEN_WIDTH, 19, SSD1306_BLACK);
  display.setCursor(0, 46);
  display.print(el);
  display.setCursor(SCREEN_WIDTH - strlen(tot) * 6, 46);
  display.print(tot);
  int barW = knownLength ? (int)((int64_t)shown * (SCREEN_WIDTH - 4) / st.durationMs) : 0;
  display.drawRoundRect(0, 56, SCREEN_WIDTH, 8, 3, SSD1306_WHITE);
  display.fillRect(2, 58, barW, 4, SSD1306_WHITE);
}

// ---------- idle animation ----------
// The pictures and their timing live in flash (panda_anim.h, made by tools/gif_to_frames.py);
// the only RAM used is the step number and when it started.
static uint8_t pandaStep = 0;
static unsigned long pandaStepAt = 0;
static bool pandaResting = false;
static bool pandaDirty = false;            // picture switched outside pandaAdvance(): redraw now

void uiPandaRest(bool rest) {
  if (rest == pandaResting) return;
  pandaResting = rest;
  pandaStep = rest ? PANDA_ANIM_REST : 0;   // dozing picture while dim; start over when woken
  pandaStepAt = millis();
  pandaDirty = true;
}

// Moves to the next step when its time is up. True when the picture changed.
static bool pandaAdvance() {
  if (pandaResting || PANDA_ANIM_STEPS < 2) return false;
  unsigned long now = millis();
  uint16_t ms = pgm_read_word(&PANDA_ANIM_SEQ[pandaStep].ms);
  if (now - pandaStepAt < ms) return false;
  // Catch up if a long frame (or the info screen) kept us away, without replaying every step.
  pandaStepAt = (now - pandaStepAt > 2000UL) ? now : pandaStepAt + ms;
  uint8_t before = pgm_read_byte(&PANDA_ANIM_SEQ[pandaStep].frame);
  pandaStep = (pandaStep + 1) % PANDA_ANIM_STEPS;
  return pgm_read_byte(&PANDA_ANIM_SEQ[pandaStep].frame) != before;
}

// Which picture the idle panda shows instead of its usual animation (nullptr = the
// animation): giggling after a pat, hungry, or what it does at this time of day.
static bool patShowing() { return petPatAt() && millis() - petPatAt() < PAT_SHOW_MS; }

static const uint8_t *moodPicture() {
  unsigned long now = millis();
  if (patShowing()) return MOOD_HAPPY;
  if (petHungry()) return MOOD_HUNGRY;
  switch (moodNow()) {
    case MOOD_NIGHT: return MOOD_SLEEP;
    case MOOD_LUNCH: return (!pandaResting && (now / 400) % 2) ? MOOD_EAT_B : MOOD_EAT_A;
    case MOOD_MORNING: return (!pandaResting && (now / 1000) % 12 >= 10) ? MOOD_YAWN : nullptr;   // a yawn every 12 s
    default: return nullptr;
  }
}

// The idle panda redraws faster while something moves (hearts, z's, munching).
static bool pandaBusy() {
  if (patShowing()) return true;
  if (pandaResting || petHungry()) return false;
  Mood m = moodNow();
  return m == MOOD_LUNCH || m == MOOD_NIGHT;
}

static void drawPanda(const AppState &st) {
  unsigned long now = millis();
  const uint8_t *pic = moodPicture();
  int py = (SCREEN_HEIGHT - PANDA_ANIM_H) / 2;
  if (pic) display.drawBitmap(0, py, pic, PANDA_ANIM_W, PANDA_ANIM_H, SSD1306_WHITE);
  else display.drawBitmap(0, py, PANDA_ANIM_FRAMES_DATA[pgm_read_byte(&PANDA_ANIM_SEQ[pandaStep].frame)],
                          PANDA_ANIM_W, PANDA_ANIM_H, SSD1306_WHITE);
  // What the panda is wearing. Headphones in Busy mode; otherwise the outfit your streaks
  // have earned, the hat for this time of day and season, and sunglasses or an umbrella
  // when the app has sent weather. The seasonal hat is skipped when the earned outfit is
  // already a head item (cap, crown), and while the panda is asleep, because its z's sit
  // where the hat goes.
  bool napping = !pic && (pandaResting || pandaStep + 3 >= PANDA_ANIM_REST);  // sleep starts 3 steps before the zzz rest step
  if (settings.busy) {
    drawHeadphones(0, py);
  } else {
    Outfit earned = outfitNow();
    drawOutfit(0, py, earned);
    uint8_t hat = hatNow();
    if (hat && hat <= OUTFIT_HATS && !napping && earned != OUTFIT_CAP && earned != OUTFIT_CROWN) {
      display.drawBitmap(OUTFIT_X, py + OUTFIT_Y, OUTFIT_CLEAR[hat - 1], OUTFIT_W, OUTFIT_H, SSD1306_BLACK);
      display.drawBitmap(OUTFIT_X, py + OUTFIT_Y, OUTFIT_LIT[hat - 1], OUTFIT_W, OUTFIT_H, SSD1306_WHITE);
    }
    if (weatherFresh(st) && moodNow() != MOOD_NIGHT) {
      if (weatherWet(st)) drawUmbrella(0, py);
      else if (strcmp(st.wxCond, "sun") == 0) drawSunglasses(0, py);
    }
  }
  int x = PANDA_ANIM_W + 4;   // text to the right of the panda
  Mood mood = moodNow();
  if (patShowing()) {                          // petted: giggles, hearts float up
    unsigned long t = now - petPatAt();
    display.setCursor(x, 6); display.print("Hehe!");
    for (int k = 0; k < 3; k++) {
      long hy = 40 - (long)(t / 40) + k * 12;
      if (hy > 14 && hy < 42) display.drawBitmap(x + 4 + k * 17, (int)hy, ICON_HEART, 7, 7, SSD1306_WHITE);
    }
  } else if (settings.busy) {
    display.setCursor(x, 6);  display.print("Busy");
    display.setCursor(x, 18); display.print("do not");
    display.setCursor(x, 28); display.print("disturb");
  } else if (!st.bleConnected && !st.spotifyDirect) {
    display.setCursor(x, 6);  display.print("Phone not");
    display.setCursor(x, 16); display.print("connected");
    display.setCursor(x, 28); display.print("zzz");
  } else if (!st.appLinked && !st.spotifyDirect) {
    display.setCursor(x, 6);  display.print("Open the");
    display.setCursor(x, 16); display.print("Bag Clip");
    display.setCursor(x, 26); display.print("app");
  } else if (notesUnread() > 0) {   // (after the connection warnings: those matter more)
    display.setCursor(x, 6);  display.print("A note for");
    display.setCursor(x, 16); display.print("you! menu");
    display.setCursor(x, 26); display.print("-> Notes");
    display.drawBitmap(x + 46, 6, ICON_HEART, 7, 7, SSD1306_WHITE);
  } else if (st.hasTrack && !st.playing) {
    display.setCursor(x, 6);  display.print("Paused");
    display.setCursor(x, 18); display.print("tap to");
    display.setCursor(x, 28); display.print("play");
  } else if (petHungry()) {
    display.setCursor(x, 6);  display.print("I'm hungry");
    display.setCursor(x, 18); display.print("Feed me in");
    display.setCursor(x, 28); display.print("the menu");
  } else if (mood == MOOD_NIGHT) {
    display.setCursor(x, 6);  display.print("Good night");
    int step = pandaResting ? 2 : (int)(now / 500) % 4;   // z, zZ, zZz drifting up
    const char *zs = "zZz";
    for (int k = 0; k < 3 && k <= step; k++) {
      display.setCursor(x + 6 + k * 9, 30 - k * 5);
      display.print(zs[k]);
    }
  } else if (mood == MOOD_MORNING) {
    display.setCursor(x, 6);  display.print("Good");
    display.setCursor(x, 16); display.print("morning!");
  } else if (mood == MOOD_LUNCH) {
    display.setCursor(x, 6);  display.print("Lunch");
    display.setCursor(x, 16); display.print("time!");
    display.setCursor(x, 28); display.print("nom nom");
  } else {
    display.setCursor(x, 6);  display.print("Nothing");
    display.setCursor(x, 16); display.print("playing");
    char line[16];
    if (weatherFresh(st) && st.wxTemp > -100) {
      snprintf(line, sizeof(line), "%d%c %.7s", st.wxTemp, (char)248, st.wxCond);
      display.setCursor(x, 28);
      display.print(line);
    } else {
      display.drawBitmap(x + 46, 26, ICON_NOTE, 7, 7, SSD1306_WHITE);
      display.setCursor(x, 28); display.print("zzz");
    }
    if (stepsHaveCount()) {
      snprintf(line, sizeof(line), "%lu", (unsigned long)stepsToday());
      display.drawBitmap(x, 36, ICON_FOOT, 7, 7, SSD1306_WHITE);
      display.setCursor(x + 10, 36);
      display.print(line);
    }
  }
  drawBt(x, 44, st.bleConnected);
#if WIFI_MODE
  drawWifi(x + 13, 44, st.wifi == NET_CONNECTED);
#endif
  drawBattery(SCREEN_WIDTH, 55);
}

static void drawInfo(const AppState &st) {
  char line[32];
  display.setCursor(0, 0);
  display.print("Bag Clip v" FW_VERSION);
  if (clockValid()) {                          // the time from the phone
    snprintf(line, sizeof(line), "%02d:%02d", clockHour(), clockMinute());
    display.setCursor(SCREEN_WIDTH - 30, 0);
    display.print(line);
  }
  display.setCursor(0, 12);
  display.print(st.appLinked ? "Phone: app linked" : st.bleConnected ? "Phone: connected" : "Phone: not connected");
  display.setCursor(0, 22);
  if (st.sourceApp[0]) { display.print("From "); display.print(st.sourceApp); }
  drawPhoneBattery(SCREEN_WIDTH - 36, 22, st.phoneBattery);
  display.setCursor(0, 34);
#if WIFI_MODE
  if (st.wifi == NET_CONNECTED) display.print(st.ip);
  else display.print("Wi-Fi not connected");
#else
  display.print("BT: " DEVICE_NAME);
#endif
  display.setCursor(0, 46);
  if (batteryPresent()) snprintf(line, sizeof(line), "Batt %d.%02d V %s", batteryMv() / 1000, (batteryMv() % 1000) / 10,
                                 batteryOnUsb() ? "USB" : "");
  else snprintf(line, sizeof(line), BATT_FITTED ? "Batt: switched off" : "Batt: off (config)");
  display.print(line);
#if WIFI_MODE
  display.setCursor(0, 56);
  snprintf(line, sizeof(line), "Spotify %d", st.lastHttpStatus);
  display.print(line);
#endif
}

void uiRender(Screen screen, const AppState &st, bool force) {
  // Moving screens get ~40 fps, static ones 4 fps to save power. The idle panda is only
  // redrawn when its picture changes (a few times a second at most) or once a second for
  // the battery / status text; while dimmed it stays on one picture.
  bool due;
  if (screen == SCR_PANDA) {
    bool newPicture = pandaAdvance() || pandaDirty;
    pandaDirty = false;
    bool hasToast = st.toast[0] && (long)(millis() - st.toastUntil) < 300;   // show and clear it promptly
    unsigned long refresh = hasToast ? 250UL : pandaBusy() ? 100UL : pandaResting ? 5000UL : 1000UL;
    due = newPicture || millis() - lastFrame >= refresh;
  } else {
    unsigned long interval = (screen == SCR_NOW_PLAYING || screen == SCR_OTA) ? FRAME_MS : 250;
    due = millis() - lastFrame >= interval;
  }
  if (!force && !due) return;
  lastFrame = millis();

  display.clearDisplay();
  display.setTextSize(1);
  char buf[24];
  switch (screen) {
    case SCR_NOW_PLAYING: drawNowPlaying(st); break;
    case SCR_PANDA:       drawPanda(st); break;
    case SCR_SETUP:
      display.drawBitmap(0, 0, ICON_BT, 7, 7, SSD1306_WHITE);
      centered("Set me up!", 4);
      if (st.wifi == NET_NEED_SETUP && st.spotifyDirect) {   // Wi-Fi mode, no network saved
        centered("Add Wi-Fi from the", 22);
        centered("phone page over", 32);
        centered("Bluetooth:", 42);
      } else {
        centered("Open the Bag Clip", 22);
        centered("app, tap Find clip,", 32);
        centered("then type the PIN:", 42);
      }
      centered(DEVICE_NAME, 54);
      break;
    case SCR_CONNECTING:
      centered("Connecting to", 14);
      centered(st.ssid[0] ? st.ssid : "Wi-Fi...", 26);
      drawBattery(SCREEN_WIDTH, 56);
      break;
    case SCR_NO_WIFI:
      centered("No saved Wi-Fi", 8);
      centered("in range.", 18);
      centered("Retrying. Add one", 36);
      centered("over Bluetooth.", 46);
      break;
    case SCR_SPOTIFY_ERROR:
      if (st.spotify == SPOT_AUTH_FAILED) {
        centered("Spotify login failed", 14);
        centered("Check secrets.h", 28);
      } else {
        centered("Can't reach Spotify", 14);
        snprintf(buf, sizeof(buf), "error %d, retrying", st.lastHttpStatus);
        centered(buf, 28);
      }
      drawStatusBar(st);
      break;
    case SCR_PASSKEY:
      centered("Bluetooth PIN", 6);
      snprintf(buf, sizeof(buf), "%06lu", (unsigned long)st.blePasskey);
      centered(buf, 24, 2);
      centered("type it on your phone", 50);
      break;
    case SCR_INFO: drawInfo(st); break;
    case SCR_OTA:
      centered("Updating firmware", 14);
      display.drawRect(4, 32, SCREEN_WIDTH - 8, 10, SSD1306_WHITE);
      display.fillRect(6, 34, (SCREEN_WIDTH - 12) * st.otaPercent / 100, 6, SSD1306_WHITE);
      centered("Don't switch off", 50);
      break;
  }
  if (st.toast[0] && (long)(millis() - st.toastUntil) < 0) {
    display.fillRoundRect(4, 22, SCREEN_WIDTH - 8, 20, 4, SSD1306_BLACK);
    display.drawRoundRect(4, 22, SCREEN_WIDTH - 8, 20, 4, SSD1306_WHITE);
    centered(st.toast, 28);
  }
  show();
}

// ---------- menu screens (menu.cpp says when to draw them) ----------
// Every menu screen has the same title bar: white, the name on the left, a hint or a
// count on the right in black.
static void menuHeader(const char *left, const char *right) {
  display.fillRect(0, 0, SCREEN_WIDTH, 11, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(3, 2);
  display.print(left);
  if (right) {
    display.setCursor(SCREEN_WIDTH - 3 - strlen(right) * 6, 2);
    display.print(right);
  }
  display.setTextColor(SSD1306_WHITE);
}

static void drawToast(const AppState &st) {
  if (st.toast[0] && (long)(millis() - st.toastUntil) < 0) {
    display.fillRoundRect(4, 22, SCREEN_WIDTH - 8, 20, 4, SSD1306_BLACK);
    display.drawRoundRect(4, 22, SCREEN_WIDTH - 8, 20, 4, SSD1306_WHITE);
    centered(st.toast, 28);
  }
}

void uiMenuList(const char *const *labels, int count, int selected, const char *title) {
  display.clearDisplay();
  menuHeader(title, "hold = OK");
  const int rows = 4, rowH = 13, top = 13;
  int first = constrain(selected - 1, 0, max(0, count - rows));
  for (int r = 0; r < rows && first + r < count; r++) {
    int i = first + r, y = top + r * rowH;
    if (i == selected) {
      display.fillRoundRect(0, y, SCREEN_WIDTH - 6, rowH - 1, 3, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    }
    display.setCursor(5, y + 2);
    display.print(labels[i]);
    display.setTextColor(SSD1306_WHITE);
  }
  // scroll bar: where the four rows sit in the whole list
  int trackH = rows * rowH - 1, thumbH = max(6, trackH * rows / count);
  int thumbY = top + (trackH - thumbH) * first / max(1, count - rows);
  for (int y = top; y < top + trackH; y += 2) display.drawPixel(SCREEN_WIDTH - 2, y, SSD1306_WHITE);
  display.fillRect(SCREEN_WIDTH - 3, thumbY, 3, thumbH, SSD1306_WHITE);
  show();
}

// The Music player (menu -> Music player). Top: title and artist, scrolling when long.
// Middle: the panda with headphones (tools/make_music_panda.py), a record that spins
// while the song plays, and previous | play or pause | next. Bottom: progress and a hint.
// Change the layout with these numbers:
static const int MUSIC_PANDA_X = 0, MUSIC_PANDA_Y = 18;   // 32x32 picture
static const int DISC_X = 52, DISC_Y = 34, DISC_R = 13;   // the record's centre and size
static const float DISC_TURN_PER_S = 3.5f;                // radians a second (about one turn in 1.8 s)
static const unsigned long BOB_MS = 400;                  // the panda nods to the beat this often
static const unsigned long HINT_SWAP_MS = 3000;           // the bottom hint changes this often

static float discAngle = 0;
static unsigned long discMs = 0;

static void drawDisc(bool spinning) {
  unsigned long now = millis();
  if (spinning) discAngle += DISC_TURN_PER_S * (float)min(now - discMs, 200UL) / 1000.0f;
  discMs = now;
  display.fillCircle(DISC_X, DISC_Y, DISC_R, SSD1306_WHITE);
  display.drawCircle(DISC_X, DISC_Y, DISC_R - 3, SSD1306_BLACK);   // grooves
  display.drawCircle(DISC_X, DISC_Y, DISC_R - 6, SSD1306_BLACK);
  // two dark wedges across the record: they turn, so it looks like it spins
  const float half = 0.3f, r = DISC_R - 1;
  for (int k = 0; k < 2; k++) {
    float a = discAngle + k * PI;
    display.fillTriangle(DISC_X, DISC_Y,
                         DISC_X + cos(a - half) * r, DISC_Y + sin(a - half) * r,
                         DISC_X + cos(a + half) * r, DISC_Y + sin(a + half) * r, SSD1306_BLACK);
  }
  display.fillCircle(DISC_X, DISC_Y, 3, SSD1306_BLACK);           // label with the hole
  display.drawPixel(DISC_X, DISC_Y, SSD1306_WHITE);
}

static void drawMusicButtons(bool playing) {
  const int y = DISC_Y;                                        // centre line of the buttons
  display.fillRect(72, y - 6, 2, 13, SSD1306_WHITE);           // |<  previous
  display.fillTriangle(83, y - 6, 83, y + 6, 75, y, SSD1306_WHITE);
  if (playing) {                                               // ||  pause (big)
    display.fillRoundRect(92, y - 8, 5, 17, 1, SSD1306_WHITE);
    display.fillRoundRect(100, y - 8, 5, 17, 1, SSD1306_WHITE);
  } else {                                                     // >   play (big)
    display.fillTriangle(92, y - 9, 92, y + 9, 106, y, SSD1306_WHITE);
  }
  display.fillTriangle(114, y - 6, 114, y + 6, 122, y, SSD1306_WHITE);   // >|  next
  display.fillRect(123, y - 6, 2, 13, SSD1306_WHITE);
}

void uiMusic(const AppState &st) {
  display.clearDisplay();
  bool playing = st.hasTrack && st.playing;
  if (st.hasTrack) {
    if (st.trackVersion != shownTrackVersion) { shownTrackVersion = st.trackVersion; scrollStart = millis(); }
    int speed = SCROLL_PX_PER_S[constrain(settings.scrollSpeed, 1, 5)];
    drawMarquee(st.title, 0, 0, speed);
    drawMarquee(st.artist, 0, 9, speed);
  } else {
    display.setCursor(0, 0); display.print("Nothing playing");
    display.setCursor(0, 9); display.print("Start a song on phone");
  }

  bool nodUp = playing && (millis() / BOB_MS) % 2;
  display.drawBitmap(MUSIC_PANDA_X, MUSIC_PANDA_Y - (nodUp ? 1 : 0), playing ? MUSIC_PANDA_VIBE : MUSIC_PANDA_WAIT,
                     MUSIC_PANDA_VIBE_W, MUSIC_PANDA_VIBE_H, SSD1306_WHITE);
  drawDisc(playing);
  drawMusicButtons(playing);

  // progress: a thin line, filled up to where the song is
  if (st.hasTrack && st.durationMs > 1) {
    long shown = st.progressMs + (playing ? (long)(millis() - st.progressStamp) : 0);
    int w = (int)((int64_t)constrain(shown, 0L, st.durationMs) * SCREEN_WIDTH / st.durationMs);
    display.drawFastHLine(0, 52, SCREEN_WIDTH, SSD1306_WHITE);
    display.fillRect(0, 51, w, 3, SSD1306_WHITE);
  }
  centered((millis() / HINT_SWAP_MS) % 2 ? "hold: back to menu" : "1:play 2:next 3:prev", 56);
  drawToast(st);
  show();
}

// The panda in Panda run, RUNNER_W x RUNNER_H (dino.h), '#' = lit. The last two rows
// have two pictures so the legs move while running. Edit the picture here.
static const char *const RUNNER_ROWS[RUNNER_H] = {
  ".....###.......###..", "....#...#.....#...#.", "....#...#######...#.", ".....#############..",
  ".....#############..", ".....###..####..###.", ".....##..#.##..#.##.", ".....##....##....##.",
  ".....###..####..###.", "......######.#####..", ".......#########....", "....############....",
  "..#########.###.....", "..#########..##.....", "....########.#......", "....#########.......",
  "....###....###......", "....###....###......",
};
static const char *const RUNNER_LEGS_B[2] = {".....###..###.......", "......##..##........"};

// Game over: the panda sits down and eats a bamboo stalk (drawn in code, it gets shorter).
// Rows 0-9 are the head from RUNNER_ROWS; these are rows 10-17.
static const char *const SIT_BODY[8] = {
  ".......#########....", "....###########.##..", "...#############....", "..##############....",
  "..##############....", "..#############.....", "##.###########.#....", "####.........###....",
};
// A new best score: the panda dances, arms up (rows 10-17; the legs swap each beat).
static const char *const DANCE_BODY[8] = {
  ".......#########....", "..#.############.#..", "..###.#########.##..", "....###########.....",
  "....##########......", "....##########......", "....###....###......", "...###......###.....",
};

// Draws picture rows; the dark pixels inside the outline are drawn dark too, so the sky
// (clouds, stars) never shows through the eye patches.
static void drawRows(int x, int y, const char *const *rows, int count) {
  for (int r = 0; r < count; r++) {
    const char *row = rows[r];
    int first = -1, last = -1;
    for (int c = 0; c < RUNNER_W; c++) if (row[c] == '#') { if (first < 0) first = c; last = c; }
    for (int c = first; first >= 0 && c <= last; c++)
      display.drawPixel(x + c, y + r, row[c] == '#' ? SSD1306_WHITE : SSD1306_BLACK);
  }
}

// pose: 0 running (legsB = the other leg picture), 1 sitting (chew = mouth open), 2 dancing
static void drawDino(int x, int y, bool legsB, int pose = 0, bool chew = false) {
  drawRows(x, y, RUNNER_ROWS, 10);                             // the head, always the same
  if (pose == 1) {
    drawRows(x, y + 10, SIT_BODY, 8);
    if (chew) display.drawFastHLine(x + 11, y + 10, 2, SSD1306_BLACK);   // mouth open
  } else if (pose == 2) {
    drawRows(x, y + 10, DANCE_BODY, 8);
  } else {
    drawRows(x, y + 10, RUNNER_ROWS + 10, RUNNER_H - 12);
    drawRows(x, y + RUNNER_H - 2, legsB ? RUNNER_LEGS_B : RUNNER_ROWS + RUNNER_H - 2, 2);
  }
}

// A bamboo leaf floating in the air (a snack), 6x4, centred on (x + 3, y).
static void drawLeaf(int x, int y) {
  static const char *const LEAF[4] = {"....##", "..####", ".####.", "##...."};
  for (int r = 0; r < 4; r++)
    for (int c = 0; c < 6; c++)
      if (LEAF[r][c] == '#') display.drawPixel(x + c, y - 2 + r, SSD1306_WHITE);
}

// The sky: the sun and two drifting clouds by day, the moon and twinkling stars by night.
static void drawSky(bool night, int run, bool clouds) {
  const int cx = 108, cy = 16;                                 // clear of the score and the texts
  if (night) {
    display.fillCircle(cx, cy, 5, SSD1306_WHITE);              // crescent moon
    display.fillCircle(cx + 3, cy - 2, 5, SSD1306_BLACK);
    static const uint8_t STARS[][2] = {{20, 12}, {44, 22}, {66, 10}, {86, 30}, {58, 34}, {30, 30}, {120, 34}, {96, 12}};
    unsigned long tw = millis() / 350;
    for (int i = 0; i < 8; i++) {
      int sx = ((STARS[i][0] - run / 16) % SCREEN_WIDTH + SCREEN_WIDTH) % SCREEN_WIDTH;   // they drift slowly
      if ((tw + i) % 4) display.drawPixel(sx, STARS[i][1], SSD1306_WHITE);
      else { display.drawPixel(sx - 1, STARS[i][1], SSD1306_WHITE); display.drawPixel(sx + 1, STARS[i][1], SSD1306_WHITE); }
    }
  } else {
    display.drawCircle(cx, cy, 4, SSD1306_WHITE);              // sun with rays
    for (int k = 0; k < 8; k++) {
      float a = k * PI / 4;
      display.drawLine(cx + cos(a) * 6, cy + sin(a) * 6, cx + cos(a) * 8, cy + sin(a) * 8, SSD1306_WHITE);
    }
    for (int i = 0; clouds && i < 2; i++) {                    // clouds: an outline, filled shape minus a smaller one
      int x = SCREEN_WIDTH + 20 - ((run / 6 + i * 70) % (SCREEN_WIDTH + 40)), y = 10 + i * 5;
      display.fillRoundRect(x, y + 3, 16, 5, 2, SSD1306_WHITE);
      display.fillCircle(x + 5, y + 3, 3, SSD1306_WHITE);
      display.fillCircle(x + 10, y + 2, 4, SSD1306_WHITE);
      display.fillRoundRect(x + 1, y + 4, 14, 3, 1, SSD1306_BLACK);
      display.fillCircle(x + 5, y + 3, 2, SSD1306_BLACK);
      display.fillCircle(x + 10, y + 2, 3, SSD1306_BLACK);
    }
  }
}

// One bamboo stalk, 3 px wide and h tall standing on the ground: a slanted cut at the
// top, a joint every 5 px (a dark notch with the joint ring bulging out under it) and a
// leaf near the top.
static void drawBamboo(int x, int ground, int h, bool leafRight) {
  int top = ground - h;
  display.fillRect(x, top, 3, h, SSD1306_WHITE);
  display.drawPixel(leafRight ? x : x + 2, top, SSD1306_BLACK);    // the cut
  for (int y = ground - 5; y > top + 2; y -= 5) {
    display.drawPixel(x + 1, y - 1, SSD1306_BLACK);
    display.drawFastHLine(x - 1, y, 5, SSD1306_WHITE);
  }
  int ly = top + 4, dir = leafRight ? 1 : -1, sx = leafRight ? x + 3 : x - 1;
  display.drawLine(sx, ly, sx + 3 * dir, ly - 3, SSD1306_WHITE);   // leaf
  display.drawPixel(sx + 2 * dir, ly - 3, SSD1306_WHITE);
}

void uiDino(const DinoGame &g) {
  const int ground = 60, px = 8;           // px: the panda's left edge (dino.cpp uses the same)
  display.clearDisplay();
  int run = (int)g.distance;
  unsigned long now = millis();
  if (g.phase != DinoGame::OVER) drawSky(g.night(), run, g.phase == DinoGame::RUNNING);   // the game-over box goes there
  for (int x = 0; x < SCREEN_WIDTH; x++)   // the ground, with small stones moving past
    if (((x + run) % 9) < 7) display.drawPixel(x, ground, SSD1306_WHITE);
  for (int i = 0; i < 4; i++) display.drawPixel((SCREEN_WIDTH - ((run / 2 + i * 37) % SCREEN_WIDTH)), ground + 2, SSD1306_WHITE);
  for (const auto &c : g.cacti) {          // bamboo: one stalk, or two side by side
    if (!c.used) continue;
    int x = (int)c.x;
    drawBamboo(x, ground, c.h, true);
    if (c.w >= 8) drawBamboo(x + 5, ground, c.h - 4, false);
  }
  for (const auto &s : g.snacks)           // leaves to catch, bobbing a little
    if (s.used) drawLeaf((int)s.x, ground - s.h + (int)((now / 250 + (int)s.x / 9) % 2));

  int py = ground - RUNNER_H;
  if (g.phase == DinoGame::OVER) {
    unsigned long t = now - g.overAt;
    if (g.newBest) {                       // dance: hop and swap legs each beat
      bool beat = (t / 300) % 2;
      drawDino(px, py - (beat ? 3 : 0), false, 2);
      for (int k = 0; k < 3; k++)          // sparkles around it
        if ((t / 200 + k) % 3 == 0) {
          int sx = px + 3 + k * 8, sy = py - 6 - (k % 2) * 4;
          display.drawFastHLine(sx - 1, sy, 3, SSD1306_WHITE);
          display.drawFastVLine(sx, sy - 1, 3, SSD1306_WHITE);
        }
    } else {                               // sit and eat the stalk, bite by bite
      int bitten = min((int)(t / 700), 8);
      drawDino(px, py, false, 1, (t / 350) % 2);
      display.fillRect(px + 17, py + 3 + bitten, 2, 15 - bitten, SSD1306_WHITE);
      if (bitten < 8) display.drawLine(px + 19, py + 5 + bitten, px + 21, py + 2 + bitten, SSD1306_WHITE);   // its leaf
    }
  } else {
    bool onGround = g.y < 0.5f;
    drawDino(px, py - (int)g.y, onGround && g.phase == DinoGame::RUNNING && (run / 6) % 2);
    if (now - g.munchAt < 500 && g.munchAt) {   // just caught a leaf: munch it, show the points
      display.drawLine(px + 12, py - (int)g.y + 10, px + 15, py - (int)g.y + 8, SSD1306_WHITE);
      display.setCursor(px + 20, py - (int)g.y - 2);
      display.print("+" STR(SNACK_POINTS));
    }
  }

  char buf[24];
  snprintf(buf, sizeof(buf), "HI %05lu %05lu", (unsigned long)dinoHighScore, (unsigned long)g.score());
  display.setCursor(SCREEN_WIDTH - strlen(buf) * 6, 0);
  display.fillRect(SCREEN_WIDTH - strlen(buf) * 6 - 1, 0, strlen(buf) * 6 + 1, 8, SSD1306_BLACK);
  display.print(buf);
  if (g.phase == DinoGame::READY) {
    centered("Tap to jump", 18);
    centered("hold = back", 30);
  } else if (g.phase == DinoGame::OVER) {
    display.fillRoundRect(30, 12, SCREEN_WIDTH - 34, 26, 4, SSD1306_BLACK);
    display.drawRoundRect(30, 12, SCREEN_WIDTH - 34, 26, 4, SSD1306_WHITE);
    const char *top = g.newBest ? "NEW BEST!" : "Game over";
    display.setCursor(30 + (SCREEN_WIDTH - 34 - (int)strlen(top) * 6) / 2, 16); display.print(top);
    display.setCursor(30 + (SCREEN_WIDTH - 34 - 10 * 6) / 2, 27); display.print("tap: again");
  }
  show();
}

// Feed panda (menu): it munches the bamboo for a few seconds, then smiles. Already fed
// today: it's full.
void uiFeed(int result, int streak, unsigned long ms) {
  display.clearDisplay();
  bool munching = result != FEED_FULL && ms < 3000;
  const uint8_t *pic = munching ? ((ms / 300) % 2 ? MOOD_EAT_B : MOOD_EAT_A) : MOOD_HAPPY;
  display.drawBitmap(0, 0, pic, PANDA_ANIM_W, PANDA_ANIM_H, SSD1306_WHITE);
  int x = PANDA_ANIM_W + 4;
  char line[16];
  if (result == FEED_FULL) {
    display.setCursor(x, 6);  display.print("I'm full!");
    display.setCursor(x, 18); display.print("Come back");
    display.setCursor(x, 28); display.print("tomorrow");
  } else if (munching) {
    display.setCursor(x, 6);  display.print("nom nom");
    display.setCursor(x, 18); display.print("nom...");
  } else {
    display.setCursor(x, 6);  display.print("Yum!");
    display.setCursor(x, 18); display.print("Thank you!");
    if (result == FEED_YUM) {
      snprintf(line, sizeof(line), "%d day%s", streak, streak == 1 ? "" : "s");
      display.setCursor(x, 32); display.print(line);
      display.setCursor(x, 42); display.print("in a row");
    }
    display.drawBitmap(SCREEN_WIDTH - 9, 6, ICON_HEART, 7, 7, SSD1306_WHITE);
  }
  display.setCursor(x, 56);
  display.print("hold:back");
  show();
}

// Breaks text into lines of at most 21 characters at spaces; returns how many lines.
static int wrapLines(const char *text, char lines[][22], int maxLines) {
  int n = 0;
  const char *p = text;
  while (*p && n < maxLines) {
    while (*p == ' ') p++;
    int len = strlen(p);
    int take = len <= 21 ? len : 21;
    if (len > 21) {
      int cut = take;
      while (cut > 0 && p[cut] != ' ') cut--;
      if (cut > 0) take = cut;
    }
    memcpy(lines[n], p, take);
    lines[n][take] = 0;
    n++;
    p += take;
  }
  return n;
}

void uiMotivation(const char *text, int number, int count) {
  display.clearDisplay();
  char right[8];
  snprintf(right, sizeof(right), "%d/%d", number, count);
  menuHeader("Motivation", right);
  char lines[4][22];
  int n = wrapLines(text, lines, 4);
  int y = 14 + (40 - n * 10) / 2;
  for (int i = 0; i < n; i++) centered(lines[i], y + i * 10);
  display.setCursor(0, 56);
  display.print("tap: next hold: back");
  show();
}

void uiChoice(const char *title, const char *const *names, int count, int selected) {
  uiChoiceHint(title, names, count, selected, nullptr);
}

// Ring my clip (the app's button): the giggling panda waves "Here I am!" with notes
// floating up, until the pad is tapped or it rings out. ms = how long it has rung.
void uiRing(unsigned long ms) {
  display.clearDisplay();
  display.drawBitmap(0, (ms / 250) % 2 ? 2 : 0, MOOD_HAPPY, PANDA_ANIM_W, PANDA_ANIM_H, SSD1306_WHITE);   // bouncing
  int x = PANDA_ANIM_W + 4;
  display.setCursor(x, 6);  display.print("Here I am!");
  for (int i = 0; i < 3; i++) {   // three notes drifting up
    int y = 46 - (int)((ms / 40 + i * 10) % 28);   // between the text lines
    display.drawBitmap(x + 4 + i * 18, y, ICON_NOTE, 7, 7, SSD1306_WHITE);
  }
  display.setCursor(x, 56); display.print("tap: stop");
  show();
}

// ---------- things the panda wears or holds ----------
// The panda picture is 64x64 (panda_anim.h): ears at the top corners, eye patches around
// x 20-25 and x 38-43, chin at about y 48, chest below that. Everything here is drawn in
// code on top of the picture, so no extra flash is needed for a new outfit.
// Light things (bow, crown) are drawn white with a black halo so they also show against
// the white fur; dark things (cap, scarf, headphones) are filled black with a white edge.

static void drawOutfit(int x0, int y0, Outfit o) {
  switch (o) {
    case OUTFIT_BOW: {                                   // a bow tie under the chin
      display.fillTriangle(x0 + 24, y0 + 47, x0 + 24, y0 + 57, x0 + 32, y0 + 52, SSD1306_BLACK);
      display.fillTriangle(x0 + 40, y0 + 47, x0 + 40, y0 + 57, x0 + 32, y0 + 52, SSD1306_BLACK);
      display.fillTriangle(x0 + 25, y0 + 48, x0 + 25, y0 + 56, x0 + 31, y0 + 52, SSD1306_WHITE);
      display.fillTriangle(x0 + 39, y0 + 48, x0 + 39, y0 + 56, x0 + 33, y0 + 52, SSD1306_WHITE);
      display.fillRect(x0 + 30, y0 + 50, 5, 5, SSD1306_BLACK);
      display.drawRect(x0 + 30, y0 + 50, 5, 5, SSD1306_WHITE);
      break;
    }
    case OUTFIT_CAP: {                                   // a cap over the forehead
      display.fillRoundRect(x0 + 18, y0 + 8, 28, 12, 5, SSD1306_BLACK);
      display.drawRoundRect(x0 + 18, y0 + 8, 28, 12, 5, SSD1306_WHITE);
      display.fillRect(x0 + 44, y0 + 17, 12, 3, SSD1306_BLACK);     // the peak
      display.drawRect(x0 + 44, y0 + 17, 12, 3, SSD1306_WHITE);
      display.drawPixel(x0 + 32, y0 + 6, SSD1306_WHITE);            // the button on top
      display.drawPixel(x0 + 32, y0 + 7, SSD1306_WHITE);
      break;
    }
    case OUTFIT_SCARF: {                                 // a scarf round the neck
      display.fillRect(x0 + 20, y0 + 48, 24, 7, SSD1306_BLACK);
      display.drawRect(x0 + 20, y0 + 48, 24, 7, SSD1306_WHITE);
      display.fillRect(x0 + 40, y0 + 53, 6, 11, SSD1306_BLACK);     // the end hanging down
      display.drawRect(x0 + 40, y0 + 53, 6, 11, SSD1306_WHITE);
      for (int y = y0 + 50; y < y0 + 54; y += 2) display.drawPixel(x0 + 26, y, SSD1306_WHITE);
      break;
    }
    case OUTFIT_CROWN: {                                 // a little crown above the ears
      display.fillRect(x0 + 23, y0 + 1, 18, 9, SSD1306_BLACK);      // halo, so it shows on fur
      for (int i = 0; i < 3; i++) {
        int cx = x0 + 26 + i * 6;
        display.fillTriangle(cx - 3, y0 + 8, cx + 3, y0 + 8, cx, y0 + 2, SSD1306_WHITE);
      }
      display.fillRect(x0 + 23, y0 + 7, 18, 3, SSD1306_WHITE);
      display.drawFastHLine(x0 + 24, y0 + 8, 16, SSD1306_BLACK);
      break;
    }
    default: break;
  }
}

// "Busy" panda: headphones on, the ear cups right over its ears.
static void drawHeadphones(int x0, int y0) {
  for (int r = 0; r < 3; r++)                             // the band over the head
    display.drawCircleHelper(x0 + 32, y0 + 20, 25 - r, 1 | 2, r == 0 ? SSD1306_BLACK : SSD1306_WHITE);
  for (int side = 0; side < 2; side++) {
    int cx = side ? x0 + 50 : x0 + 8;
    display.fillRoundRect(cx, y0 + 16, 7, 14, 3, SSD1306_BLACK);
    display.drawRoundRect(cx, y0 + 16, 7, 14, 3, SSD1306_WHITE);
  }
}

// Weather panda: sunglasses when it's sunny, an umbrella when it isn't.
static void drawSunglasses(int x0, int y0) {
  display.fillRect(x0 + 15, y0 + 25, 34, 9, SSD1306_BLACK);
  display.drawRect(x0 + 15, y0 + 25, 34, 9, SSD1306_WHITE);
  display.drawFastVLine(x0 + 32, y0 + 25, 9, SSD1306_WHITE);        // the bridge
  display.drawFastHLine(x0 + 17, y0 + 27, 5, SSD1306_WHITE);        // a glint
}

static void drawUmbrella(int x0, int y0) {
  const int cx = x0 + 13, cy = y0 + 13;
  display.fillCircle(cx, cy, 13, SSD1306_BLACK);                    // halo
  for (int r = 12; r > 0; r--)
    display.drawCircleHelper(cx, cy, r, 1 | 2, SSD1306_WHITE);      // the dome, filled
  display.fillRect(cx - 13, cy + 1, 27, 2, SSD1306_BLACK);
  display.drawFastHLine(cx - 12, cy, 25, SSD1306_WHITE);
  display.drawFastVLine(cx, cy, 24, SSD1306_WHITE);                 // the stick
  display.drawFastVLine(cx + 1, cy, 24, SSD1306_BLACK);
  display.drawCircleHelper(cx + 3, cy + 22, 3, 8, SSD1306_WHITE);   // the handle
}

// true when the weather we were sent is recent enough to show (the app refreshes it).
static bool weatherFresh(const AppState &st) {
  return st.wxCond[0] && clockValid() && (uint32_t)time(nullptr) - st.wxAt < 4UL * 3600UL;
}

static bool weatherWet(const AppState &st) {
  return strcmp(st.wxCond, "rain") == 0 || strcmp(st.wxCond, "storm") == 0 || strcmp(st.wxCond, "snow") == 0;
}

// ---------- alerts the main loop draws over everything ----------

// Silent hours: no beep, so blink the screen instead. Takes about half a second; the
// caller then redraws whatever was underneath.
void uiFlash() {
  for (int k = 0; k < 3; k++) {
    display.fillScreen(SSD1306_WHITE);
    uiSetContrast(255);
    show();
    delay(90);
    display.fillScreen(SSD1306_BLACK);
    show();
    delay(110);
  }
  shownValid = false;
}

// The hold meter: hold the pad and the screen says what letting go will do.
void uiHold(unsigned long heldMs) {
  display.clearDisplay();
  const char *what = heldMs < HOLD_PHONE_MS ? "Menu" : heldMs < HOLD_SOS_MS ? "Ring phone" : "SOS";
  centered("Keep holding...", 2);
  centered(what, 18, 2);
  // the bar, with a mark where each thing starts
  const int x = 6, y = 40, w = SCREEN_WIDTH - 12;
  display.drawRoundRect(x, y, w, 9, 3, SSD1306_WHITE);
  unsigned long full = HOLD_SOS_MS;
  int fill = (int)(min(heldMs, full) * (w - 4) / full);
  display.fillRect(x + 2, y + 2, fill, 5, SSD1306_WHITE);
  static const unsigned long MARKS[] = {HOLD_PHONE_MS, HOLD_SOS_MS};
  for (unsigned long mark : MARKS) {
    int mx = x + 2 + (int)(mark * (w - 4) / full);
    display.drawFastVLine(min(mx, x + w - 2), y - 3, 3, SSD1306_WHITE);
  }
  display.setCursor(x, 52);
  display.print("menu");
  display.setCursor(x + 40, 52);
  display.print("phone");
  display.setCursor(SCREEN_WIDTH - 24, 52);
  display.print("SOS");
  show();
}

void uiFindPhone(unsigned long ms, bool linked) {
  display.clearDisplay();
  display.drawBitmap(0, (ms / 250) % 2 ? 1 : 0, MOOD_HAPPY, PANDA_ANIM_W, PANDA_ANIM_H, SSD1306_WHITE);
  int x = PANDA_ANIM_W + 4;
  if (!linked) {
    display.setCursor(x, 10); display.print("Phone not");
    display.setCursor(x, 20); display.print("connected");
    display.setCursor(x, 40); display.print("Open the");
    display.setCursor(x, 50); display.print("app");
  } else {
    display.setCursor(x, 6);  display.print("Ringing");
    display.setCursor(x, 16); display.print("your phone");
    // a little phone with sound coming out of it
    int px = x + 12, py = 30;
    display.drawRoundRect(px, py, 12, 20, 2, SSD1306_WHITE);
    display.drawFastHLine(px + 4, py + 17, 4, SSD1306_WHITE);
    for (int k = 0; k < 3; k++)
      if ((ms / 200 + k) % 3) display.drawCircleHelper(px + 12, py + 9, 4 + k * 4, 2 | 4, SSD1306_WHITE);
    display.setCursor(x, 56); display.print("tap: stop");
  }
  show();
}

void uiSos(int secsLeft, int stage) {
  display.clearDisplay();
  bool flash = (millis() / 300) % 2;
  if (stage == 0 && flash) {
    display.fillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
  }
  char buf[22];
  centered("SOS", 2, 2);
  if (stage == 0) {
    snprintf(buf, sizeof(buf), "sending in %d", max(0, secsLeft));
    centered(buf, 26);
    centered("your place goes to", 38);
    centered("your contact", 48);
    centered("tap: stop", 56);
  } else if (stage == 1) {
    centered("Sent", 26, 2);
    centered("your contact has", 46);
    centered("your location", 55);
  } else if (stage == 2) {
    centered("Phone not", 26);
    centered("connected", 36);
    centered("open the app", 50);
  } else {
    centered("Called off", 30);
    centered("all good", 44);
  }
  display.setTextColor(SSD1306_WHITE);
  show();
}

void uiLeaveAlert(unsigned long ms) {
  display.clearDisplay();
  bool flash = (ms / 400) % 2;
  if (flash) {
    display.fillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
  }
  centered("You forgot", 6, 2);
  centered("your bag!", 24, 2);
  centered("your phone walked off", 46);
  centered("tap: I've got it", 56);
  display.setTextColor(SSD1306_WHITE);
  show();
}

void uiNightLight(unsigned long ms) {
  display.fillScreen(SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  unsigned long left = ms < NIGHT_LIGHT_MS ? (NIGHT_LIGHT_MS - ms) / 1000 : 0;
  char buf[22];
  snprintf(buf, sizeof(buf), "tap: off  %lus", left);
  display.setCursor((SCREEN_WIDTH - (int)strlen(buf) * 6) / 2, 56);
  display.print(buf);
  display.setTextColor(SSD1306_WHITE);
  show();
}

static const uint8_t *reminderIcon(uint8_t kind) {
  switch (kind) {
    case RK_WATER:   return ICON_DROP;
    case RK_PILL:    return ICON_PILL;
    case RK_CLASS:   return ICON_BOOK;
    case RK_STRETCH: return ICON_BODY;
    case RK_BED:     return ICON_MOON;
    default:         return ICON_BELL;
  }
}

void uiReminder(const char *label, uint8_t kind, unsigned long ms, bool done) {
  display.clearDisplay();
  // the icon, drawn big (each pixel as a 4x4 block) so it reads at arm's length
  const uint8_t *icon = reminderIcon(kind);
  int bob = (int)((ms / 350) % 2);
  for (int r = 0; r < 7; r++) {
    uint8_t row = pgm_read_byte(&icon[r]);
    for (int c = 0; c < 8; c++)
      if (row & (0x80 >> c)) display.fillRect(6 + c * 4, 14 + r * 4 + bob, 4, 4, SSD1306_WHITE);
  }
  int x = 44;
  if (done) {
    display.setCursor(x, 18); display.print("Done!");
    display.drawBitmap(x + 40, 17, ICON_TICK, 7, 7, SSD1306_WHITE);
    display.setCursor(x, 32); display.print("nice one");
  } else {
    char lines[2][22];
    int n = wrapLines(label, lines, 2);
    for (int i = 0; i < n; i++) { display.setCursor(x, 14 + i * 11); display.print(lines[i]); }
    if (clockValid()) {
      char t[8];
      snprintf(t, sizeof(t), "%02d:%02d", clockHour(), clockMinute());
      display.setCursor(x, 38);
      display.print(t);
    }
    display.setCursor(0, 56);
    display.print("tap: done  hold: menu");
  }
  show();
}

void uiNote(const char *from, const char *text, bool heart, unsigned long ms) {
  display.clearDisplay();
  char head[22];
  snprintf(head, sizeof(head), "Note from %s", from[0] ? from : "family");
  menuHeader(head, nullptr);
  char lines[3][22];
  int n = wrapLines(text, lines, 3);
  for (int i = 0; i < n; i++) centered(lines[i], 16 + i * 10);
  for (int k = 0; heart && k < 3; k++) {     // hearts floating up
    int hy = 52 - (int)((ms / 45 + k * 12) % 36);
    display.drawBitmap(8 + k * 48, hy, ICON_HEART, 7, 7, SSD1306_WHITE);
  }
  display.setCursor(0, 56);
  display.print("tap: thanks!");
  show();
}

void uiHello(const char *name, unsigned long ms) {
  display.clearDisplay();
  // our panda on the left waving, the other clip's panda on the right
  bool wave = (ms / 300) % 2;
  display.drawBitmap(-6, 0, MOOD_HAPPY, PANDA_ANIM_W, PANDA_ANIM_H, SSD1306_WHITE);
  display.drawBitmap(70, wave ? 1 : 0, MOOD_HAPPY, PANDA_ANIM_W, PANDA_ANIM_H, SSD1306_WHITE);
  display.fillRect(56, 0, 14, SCREEN_HEIGHT, SSD1306_BLACK);
  display.fillRect(28, 2, 72, 12, SSD1306_BLACK);
  centered("Hello!", 4);
  char buf[16];
  snprintf(buf, sizeof(buf), "%.14s", name);
  display.fillRect(30, 43, 68, 13, SSD1306_BLACK);   // the name below the two faces
  display.setCursor(30 + (68 - (int)strlen(buf) * 6) / 2, 46);
  display.print(buf);
  if (wave) display.drawBitmap(60, 30, ICON_HEART, 7, 7, SSD1306_WHITE);
  show();
}

void uiCelebrate(uint32_t steps, unsigned long ms) {
  display.clearDisplay();
  int hop = (int)((ms / 250) % 2) * 3;
  display.drawBitmap(0, 2 - hop, MOOD_HAPPY, PANDA_ANIM_W, PANDA_ANIM_H, SSD1306_WHITE);
  int x = PANDA_ANIM_W + 4;
  char buf[16];
  display.setCursor(x, 8);  display.print("Goal!");
  snprintf(buf, sizeof(buf), "%lu", (unsigned long)steps);
  display.setCursor(x, 22); display.print(buf);
  display.setCursor(x, 32); display.print("steps");
  for (int k = 0; k < 4; k++)                    // sparkles
    if ((ms / 180 + k) % 3 == 0) {
      int sx = x + 4 + k * 13, sy = 46 + (k % 2) * 6;
      display.drawFastHLine(sx - 2, sy, 5, SSD1306_WHITE);
      display.drawFastVLine(sx, sy - 2, 5, SSD1306_WHITE);
    }
  show();
}

// ---------- menu screens: the day ----------

void uiClock(const AppState &st) {
  display.clearDisplay();
  if (!clockValid()) {
    centered("No clock yet", 18);
    centered("open the Bag Clip", 34);
    centered("app on your phone", 44);
    show();
    return;
  }
  char buf[24];
  time_t t = time(nullptr);
  struct tm tm;
  gmtime_r(&t, &tm);                                  // the clock holds local time
  snprintf(buf, sizeof(buf), "%02d:%02d", tm.tm_hour, tm.tm_min);
  centered(buf, 12, 3);
  // the seconds creep along under the time
  display.drawFastHLine(10, 40, SCREEN_WIDTH - 20, SSD1306_WHITE);
  display.fillRect(10, 38, (SCREEN_WIDTH - 20) * tm.tm_sec / 60, 4, SSD1306_WHITE);
  static const char *const DAYS[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  static const char *const MONTHS[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                       "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  snprintf(buf, sizeof(buf), "%s %d %s", DAYS[tm.tm_wday % 7], tm.tm_mday, MONTHS[tm.tm_mon % 12]);
  centered(buf, 46);
  if (soundQuietNow()) { display.setCursor(0, 56); display.print("silent hours"); }
  drawBattery(SCREEN_WIDTH, 56);
  display.setCursor(0, 0);
  display.print(st.playing ? "playing" : "");
  show();
}

void uiSteps(uint32_t steps, uint16_t goal, bool haveCount, bool onClip) {
  display.clearDisplay();
  menuHeader("Steps", onClip ? "clip" : "phone");
  if (!haveCount) {
    centered("No step count yet", 24);
    centered("switch it on in the app", 38);
    show();
    return;
  }
  char buf[16];
  snprintf(buf, sizeof(buf), "%lu", (unsigned long)steps);
  display.drawBitmap(4, 22, ICON_FOOT, 7, 7, SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(16, 18);
  display.print(buf);
  display.setTextSize(1);
  bool done = goal && steps >= goal;
  if (goal) {
    snprintf(buf, sizeof(buf), "of %u", goal);
    display.setCursor(16, 36);
    display.print(buf);
    int w = SCREEN_WIDTH - 8;
    display.drawRoundRect(4, 46, w, 8, 3, SSD1306_WHITE);
    display.fillRect(6, 48, (int)min((uint32_t)(w - 4), (uint32_t)((uint64_t)steps * (w - 4) / goal)), 4, SSD1306_WHITE);
  }
  if (done) {                                        // the panda dances in the corner
    int hop = (int)((millis() / 250) % 2);
    display.fillRect(SCREEN_WIDTH - 34, 12, 34, 32, SSD1306_BLACK);
    display.drawBitmap(SCREEN_WIDTH - 33, 12 - hop, MUSIC_PANDA_VIBE, MUSIC_PANDA_VIBE_W,
                       MUSIC_PANDA_VIBE_H, SSD1306_WHITE);
    display.setCursor(64, 36);     // between "of 6000" and the dancing panda
    display.print("Goal!");
  }
  display.setCursor(0, 56);
  display.print("hold: back");
  show();
}

// A little weather picture: the sun, a cloud, rain, snow or a storm.
static void drawWeatherArt(int cx, int cy, const char *cond, unsigned long ms) {
  bool sun = strcmp(cond, "sun") == 0, cloud = strcmp(cond, "cloud") == 0;
  bool rain = strcmp(cond, "rain") == 0, storm = strcmp(cond, "storm") == 0;
  bool snow = strcmp(cond, "snow") == 0, fog = strcmp(cond, "fog") == 0;
  if (sun || cloud) {
    int sx = cloud ? cx - 7 : cx, sy = cloud ? cy - 6 : cy;
    display.fillCircle(sx, sy, 7, SSD1306_WHITE);
    for (int k = 0; k < 8 && !cloud; k++) {
      float a = k * PI / 4 + (ms % 4000) / 4000.0f * PI / 4;
      display.drawLine(sx + cos(a) * 9, sy + sin(a) * 9, sx + cos(a) * 12, sy + sin(a) * 12, SSD1306_WHITE);
    }
  }
  if (cloud || rain || storm || snow || fog) {
    int y = cy - 2;
    display.fillRoundRect(cx - 14, y, 28, 9, 4, SSD1306_WHITE);
    display.fillCircle(cx - 6, y, 6, SSD1306_WHITE);
    display.fillCircle(cx + 4, y - 2, 7, SSD1306_WHITE);
    if (fog) for (int k = 0; k < 3; k++) display.drawFastHLine(cx - 12 + (k % 2) * 4, y + 12 + k * 4, 20, SSD1306_WHITE);
    for (int k = 0; (rain || storm) && k < 4; k++) {   // falling drops
      int dx = cx - 10 + k * 7;
      int dy = y + 11 + (int)((ms / 70 + k * 5) % 14);
      display.drawLine(dx, dy, dx - 1, dy + 3, SSD1306_WHITE);
    }
    for (int k = 0; snow && k < 4; k++) {
      int dx = cx - 10 + k * 7;
      int dy = y + 11 + (int)((ms / 110 + k * 5) % 14);
      display.drawPixel(dx, dy, SSD1306_WHITE);
      display.drawFastHLine(dx - 1, dy, 3, SSD1306_WHITE);
      display.drawFastVLine(dx, dy - 1, 3, SSD1306_WHITE);
    }
    if (storm && (ms / 400) % 2) {                     // a flash of lightning
      display.drawLine(cx + 2, y + 10, cx - 2, y + 16, SSD1306_WHITE);
      display.drawLine(cx - 2, y + 16, cx + 3, y + 16, SSD1306_WHITE);
      display.drawLine(cx + 3, y + 16, cx - 2, y + 23, SSD1306_WHITE);
    }
  }
}

void uiWeather(const AppState &st) {
  display.clearDisplay();
  menuHeader("Weather", st.wxCond[0] ? st.wxCond : nullptr);
  if (!weatherFresh(st)) {
    centered("No weather yet", 22);
    centered("add your town in", 36);
    centered("the Bag Clip app", 46);
    show();
    return;
  }
  unsigned long ms = millis();
  drawWeatherArt(28, 28, st.wxCond, ms);
  char buf[16];
  if (st.wxTemp > -100) {
    snprintf(buf, sizeof(buf), "%d%c", st.wxTemp, (char)248);     // cp437 degree sign
    display.setTextSize(2);
    display.setCursor(60, 16);
    display.print(buf);
    display.setTextSize(1);
  }
  if (st.wxMax > -100) {
    snprintf(buf, sizeof(buf), "high %d", st.wxMax);
    display.setCursor(60, 34);
    display.print(buf);
  }
  char lines[1][22];
  const char *tip = st.wxTip[0] ? st.wxTip : (weatherWet(st) ? "Take an umbrella" : "Have a lovely day");
  if (wrapLines(tip, lines, 1) > 0) centered(lines[0], 46);
  display.setCursor(0, 56);
  display.print("hold: back");
  show();
}

void uiRemindersList(const int *slots, int count, int selected) {
  display.clearDisplay();
  menuHeader("Reminders", "2tap=ok");
  if (count == 0) {
    centered("Nothing set", 24);
    centered("add some in the app", 38);
    show();
    return;
  }
  const int rows = 4, rowH = 11, top = 12;
  int first = constrain(selected - 1, 0, max(0, count - rows));
  for (int r = 0; r < rows && first + r < count; r++) {
    int i = first + r, slot = slots[i], y = top + r * rowH;
    Reminder rem;
    if (!reminderGet(slot, rem)) continue;
    bool sel = i == selected;
    if (sel) {
      display.fillRoundRect(0, y, SCREEN_WIDTH, rowH - 1, 2, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    }
    char line[22];
    snprintf(line, sizeof(line), "%02d:%02d %-10.10s", rem.hour, rem.minute, rem.label);
    display.setCursor(2, y + 2);
    display.print(line);
    if (!rem.on) display.print("off");
    else if (reminderDoneToday(slot)) display.drawBitmap(SCREEN_WIDTH - 10, y + 1, ICON_TICK, 7, 7,
                                                        sel ? SSD1306_BLACK : SSD1306_WHITE);
    display.setTextColor(SSD1306_WHITE);
  }
  display.setCursor(0, 56);
  display.print("tap: next  hold: back");
  show();
}

void uiHabitsList(int selected, bool justTicked) {
  display.clearDisplay();
  menuHeader("Habits", "2tap=tick");
  int shown = 0;
  for (int i = 0; i < HABIT_SLOTS && shown < 4; i++) {
    Habit h;
    if (!habitGet(i, h)) continue;
    int y = 12 + shown * 11;
    bool sel = i == selected;
    if (sel) {
      display.fillRoundRect(0, y, SCREEN_WIDTH, 10, 2, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    }
    char line[22];
    snprintf(line, sizeof(line), "%-9.9s %3u day%s", h.label, h.streak, h.streak == 1 ? "" : "s");
    display.setCursor(2, y + 2);
    display.print(line);
    if (habitDoneToday(i)) display.drawBitmap(SCREEN_WIDTH - 10, y + 1, ICON_TICK, 7, 7,
                                              sel ? SSD1306_BLACK : SSD1306_WHITE);
    display.setTextColor(SSD1306_WHITE);
    shown++;
  }
  if (shown == 0) {
    centered("No habits yet", 24);
    centered("add some in the app", 38);
  }
  display.setCursor(0, 56);
  display.print(justTicked ? "Ticked off! nice one" : "tap: next  hold: back");
  show();
}

// Breathing exercise: the panda's head stays put and its belly grows and shrinks with
// your breath. phase 0 = in, 1 = hold, 2 = out.
void uiBreathe(uint8_t phase, unsigned long inPhase, unsigned long phaseLen, int cycles) {
  display.clearDisplay();
  float part = phaseLen ? (float)min(inPhase, phaseLen) / (float)phaseLen : 0;
  float size = phase == 0 ? part : phase == 1 ? 1.0f : 1.0f - part;     // 0 = small, 1 = full
  // the panda's head, with the picture's own body rubbed out
  display.drawBitmap(0, 0, MOOD_HAPPY, PANDA_ANIM_W, PANDA_ANIM_H, SSD1306_WHITE);
  display.fillRect(0, 49, PANDA_ANIM_W, SCREEN_HEIGHT - 49, SSD1306_BLACK);
  int r = 5 + (int)(size * 8);
  display.fillCircle(32, 50 + r / 2, r, SSD1306_WHITE);                 // the belly
  display.drawCircle(32, 50 + r / 2, r, SSD1306_BLACK);
  display.drawFastHLine(32 - r + 2, 50 + r / 2, 2 * r - 4, SSD1306_BLACK);
  int x = PANDA_ANIM_W + 2;
  display.setCursor(x, 8);
  display.print(phase == 0 ? "Breathe in" : phase == 1 ? "Hold it" : "Breathe out");
  // a bar that fills with the phase
  display.drawRect(x, 22, 60, 7, SSD1306_WHITE);
  display.fillRect(x + 1, 23, (int)(part * 58), 5, SSD1306_WHITE);
  char buf[16];
  snprintf(buf, sizeof(buf), "%d round%s", cycles, cycles == 1 ? "" : "s");
  display.setCursor(x, 36);
  display.print(buf);
  display.setCursor(x, 56);
  display.print("hold:back");
  show();
}

void uiCard(int index, int count, bool showAnswer) {
  display.clearDisplay();
  char right[10];
  snprintf(right, sizeof(right), "%d/%d", count ? index + 1 : 0, count);
  menuHeader("Flashcards", right);
  if (count == 0) {
    centered("No cards yet", 24);
    centered("type them in the app", 38);
    show();
    return;
  }
  char lines[2][22];
  int n = wrapLines(cardQuestion(index), lines, 2);
  for (int i = 0; i < n; i++) centered(lines[i], 14 + i * 10);
  if (showAnswer) {
    display.drawFastHLine(8, 35, SCREEN_WIDTH - 16, SSD1306_WHITE);
    int m = wrapLines(cardAnswer(index), lines, 2);
    for (int i = 0; i < m; i++) centered(lines[i], 39 + i * 10);
  }
  display.setCursor(0, 56);
  display.print(showAnswer ? "tap: next card" : "tap: show the answer");
  show();
}

void uiNotesList(int index) {
  display.clearDisplay();
  int count = noteCount();
  char right[10];
  snprintf(right, sizeof(right), "%d/%d", count ? index + 1 : 0, count);
  menuHeader("Notes", right);
  Note n;
  if (!noteGet(index, n)) {
    centered("No notes yet", 24);
    centered("the family can send", 36);
    centered("one from the app", 46);
    show();
    return;
  }
  display.setCursor(2, 13);
  display.print(n.from[0] ? n.from : "family");
  if (n.heart) display.drawBitmap(SCREEN_WIDTH - 10, 13, ICON_HEART, 7, 7, SSD1306_WHITE);
  char lines[3][22];
  int lineCount = wrapLines(n.text, lines, 3);
  for (int i = 0; i < lineCount; i++) { display.setCursor(2, 24 + i * 10); display.print(lines[i]); }
  display.setCursor(0, 56);
  display.print("tap: next  hold: back");
  show();
}

void uiBusy(bool on) {
  display.clearDisplay();
  display.drawBitmap(0, 0, MOOD_HAPPY, PANDA_ANIM_W, PANDA_ANIM_H, SSD1306_WHITE);
  if (on) drawHeadphones(0, 0);
  menuHeader("Busy mode", on ? "ON" : "off");   // over the picture, so the title stays clear
  int x = PANDA_ANIM_W + 4;
  if (on) {
    display.setCursor(x, 16); display.print("Busy");
    display.setCursor(x, 28); display.print("do not");
    display.setCursor(x, 38); display.print("disturb");
  } else {
    display.setCursor(x, 20); display.print("Reminders");
    display.setCursor(x, 30); display.print("and hellos");
    display.setCursor(x, 40); display.print("are on");
  }
  display.fillRect(0, 53, SCREEN_WIDTH, 11, SSD1306_BLACK);   // clear a line for the hint
  display.setCursor(0, 56);
  display.print("tap change  hold save");
  show();
}

void uiOutfits() {
  display.clearDisplay();
  Outfit o = outfitNow();
  uint16_t days = outfitStreak();
  display.drawBitmap(0, 0, MOOD_HAPPY, PANDA_ANIM_W, PANDA_ANIM_H, SSD1306_WHITE);
  drawOutfit(0, 0, o);
  menuHeader("Outfits", nullptr);               // over the picture, so the title stays clear
  int x = PANDA_ANIM_W + 4;
  char buf[24];
  display.setCursor(x, 16);
  display.print(outfitName(o));
  snprintf(buf, sizeof(buf), "%u day%s", days, days == 1 ? "" : "s");
  display.setCursor(x, 28);
  display.print(buf);
  display.setCursor(x, 38);
  display.print("in a row");
  // The next outfit goes across the bottom, where there is room for the whole line.
  display.fillRect(0, 46, SCREEN_WIDTH, 18, SSD1306_BLACK);
  if (o + 1 < OUTFIT_COUNT) {
    Outfit next = (Outfit)(o + 1);
    snprintf(buf, sizeof(buf), "next: %s at %u", outfitName(next), outfitDaysFor(next));
    centered(buf, 48);
  } else {
    centered("the whole wardrobe!", 48);
  }
  display.setCursor(0, 56);
  display.print("hold: back");
  show();
}

void uiChoiceHint(const char *title, const char *const *names, int count, int selected, const char *hint) {
  display.clearDisplay();
  menuHeader(title, nullptr);
  int w = count > 3 ? 28 : 38, gap = 4;
  int x0 = (SCREEN_WIDTH - count * w - (count - 1) * gap) / 2;
  for (int i = 0; i < count; i++) {
    int x = x0 + i * (w + gap);
    if (i == selected) {
      display.fillRoundRect(x, 18, w, 18, 3, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    } else {
      display.drawRoundRect(x, 18, w, 18, 3, SSD1306_WHITE);
    }
    display.setCursor(x + (w - (int)strlen(names[i]) * 6) / 2, 23);
    display.print(names[i]);
    display.setTextColor(SSD1306_WHITE);
  }
  if (hint) centered(hint, 42);
  display.setCursor(1, 52);
  display.print("tap change  hold save");
  show();
}

// ---------- Bamboo stack ----------
void uiStack(const StackGame &g) {
  display.clearDisplay();
  const int ground = SCREEN_HEIGHT - 2;
  for (int i = 0; i < g.kept; i++) {                   // the pile, lowest first
    int y = ground - (i + 1) * STACK_BLOCK_H;
    display.fillRect(g.pile[i].x, y, g.pile[i].w, STACK_BLOCK_H - 1, SSD1306_WHITE);
    display.drawFastHLine(g.pile[i].x + 1, y + 2, max(0, g.pile[i].w - 2), SSD1306_BLACK);   // bamboo joint
  }
  display.drawFastHLine(0, ground, SCREEN_WIDTH, SSD1306_WHITE);
  if (g.phase == StackGame::RUNNING) {                 // the piece sliding across
    int y = ground - (g.kept + 1) * STACK_BLOCK_H - 2;
    display.fillRect((int)g.x, y, g.w, STACK_BLOCK_H - 1, SSD1306_WHITE);
    display.drawFastHLine((int)g.x + 1, y + 2, max(0, g.w - 2), SSD1306_BLACK);
  }
  char buf[22];
  snprintf(buf, sizeof(buf), "HI %03u  %03u", stackHighScore, g.score());
  display.fillRect(SCREEN_WIDTH - (int)strlen(buf) * 6 - 1, 0, strlen(buf) * 6 + 1, 8, SSD1306_BLACK);
  display.setCursor(SCREEN_WIDTH - strlen(buf) * 6, 0);
  display.print(buf);
  if (g.phase == StackGame::READY) {
    centered("Bamboo stack", 12);
    centered("tap: drop it", 24);
    centered("hold: back", 34);
  } else if (g.phase == StackGame::OVER) {
    display.fillRoundRect(16, 14, SCREEN_WIDTH - 32, 28, 4, SSD1306_BLACK);
    display.drawRoundRect(16, 14, SCREEN_WIDTH - 32, 28, 4, SSD1306_WHITE);
    const char *top = g.newBest ? "NEW BEST!" : "Toppled!";
    display.setCursor(16 + (SCREEN_WIDTH - 32 - (int)strlen(top) * 6) / 2, 18);
    display.print(top);
    snprintf(buf, sizeof(buf), "%u high  tap", g.score());
    display.setCursor(16 + (SCREEN_WIDTH - 32 - (int)strlen(buf) * 6) / 2, 30);
    display.print(buf);
  } else if (g.lastPerfect && g.perfects) {
    snprintf(buf, sizeof(buf), "perfect x%u", g.perfects);
    centered(buf, 12);
  }
  show();
}

#ifdef UI_PREVIEW
// tools/preview builds this file on a PC to check the screens without the hardware; this
// hands it the finished picture. It is never compiled into the firmware.
extern "C" uint8_t *previewBuffer() { return display.getBuffer(); }
#endif
