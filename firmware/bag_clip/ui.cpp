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
  // The hat for this time of day. Not while the panda is asleep (its z's sit where the hat
  // goes): the dimmed picture, or the last steps of the animation, which are the nap.
  uint8_t hat = outfitNow();
  bool napping = !pic && (pandaResting || pandaStep + 3 >= PANDA_ANIM_REST);   // sleep starts 3 steps before the zzz rest step
  if (hat && hat <= OUTFIT_HATS && !napping) {
    display.drawBitmap(OUTFIT_X, py + OUTFIT_Y, OUTFIT_CLEAR[hat - 1], OUTFIT_W, OUTFIT_H, SSD1306_BLACK);
    display.drawBitmap(OUTFIT_X, py + OUTFIT_Y, OUTFIT_LIT[hat - 1], OUTFIT_W, OUTFIT_H, SSD1306_WHITE);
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
  } else if (!st.bleConnected && !st.spotifyDirect) {
    display.setCursor(x, 6);  display.print("Phone not");
    display.setCursor(x, 16); display.print("connected");
    display.setCursor(x, 28); display.print("zzz");
  } else if (!st.appLinked && !st.spotifyDirect) {
    display.setCursor(x, 6);  display.print("Open the");
    display.setCursor(x, 16); display.print("Bag Clip");
    display.setCursor(x, 26); display.print("app");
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
    display.drawBitmap(x + 46, 26, ICON_NOTE, 7, 7, SSD1306_WHITE);
    display.setCursor(x, 28); display.print("zzz");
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

void uiMenuList(const char *const *labels, int count, int selected) {
  display.clearDisplay();
  menuHeader("Menu", "hold = OK");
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
  display.clearDisplay();
  menuHeader(title, nullptr);
  int w = 38, gap = 4, x0 = (SCREEN_WIDTH - count * w - (count - 1) * gap) / 2;
  for (int i = 0; i < count; i++) {
    int x = x0 + i * (w + gap);
    if (i == selected) {
      display.fillRoundRect(x, 20, w, 18, 3, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    } else {
      display.drawRoundRect(x, 20, w, 18, 3, SSD1306_WHITE);
    }
    display.setCursor(x + (w - strlen(names[i]) * 6) / 2, 25);
    display.print(names[i]);
    display.setTextColor(SSD1306_WHITE);
  }
  display.setCursor(1, 52);
  display.print("tap change  hold save");
  show();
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

// A reminder from the app is due: the message in the middle, the time in the header,
// until the pad is tapped (reminders.cpp ends it).
void uiReminder(const char *text, uint32_t at) {
  display.clearDisplay();
  char hhmm[8] = "";
  time_t t = (time_t)at;
  struct tm tmv;
  gmtime_r(&t, &tmv);   // the clock holds the local time as if it were UTC
  strftime(hhmm, sizeof(hhmm), "%H:%M", &tmv);
  menuHeader("Reminder", hhmm);
  char lines[2][22];
  int n = wrapLines(text, lines, 2);
  int y = 22 + (30 - n * 12) / 2;
  for (int i = 0; i < n; i++) centered(lines[i], y + i * 12);
  display.setCursor(0, 56);
  display.print("tap: OK");
  show();
}

// Menu -> Reminders: one upcoming reminder per screen (tap = next, hold = back).
// entry = nullptr when there are none.
void uiReminderEntry(const char *text, uint32_t at, int index, int total) {
  display.clearDisplay();
  if (!text) {
    menuHeader("Reminders", nullptr);
    centered("No reminders set", 20);
    centered("Add them in the", 32);
    centered("Bag Clip app", 42);
    show();
    return;
  }
  char right[8];
  snprintf(right, sizeof(right), "%d/%d", index + 1, total);
  menuHeader("Reminders", right);
  char when[24] = "";
  time_t t = (time_t)at;
  struct tm tmv;
  gmtime_r(&t, &tmv);
  strftime(when, sizeof(when), "%a %d %b %H:%M", &tmv);
  centered(when, 16);
  char lines[2][22];
  int n = wrapLines(text, lines, 2);
  for (int i = 0; i < n; i++) centered(lines[i], 30 + i * 11);
  display.setCursor(0, 56);
  display.print("tap: next hold: back");
  show();
}
