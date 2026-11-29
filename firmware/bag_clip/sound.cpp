#include "sound.h"
#include "config.h"
#include "settings.h"

// A tune is a list of notes: pitch in Hz (0 = a rest) and length in ms, ending with {0, 0}.
// Notes of 60 ms or more get a short gap at the end so repeated notes sound separate.
// A piezo is loudest around 2-4 kHz and quiet below 1 kHz, so the tunes sit high.
struct Note { uint16_t hz, ms; };
#define END {0, 0}

// note pitches (Hz)
enum : uint16_t {
  G5 = 784, A5 = 880, B5 = 988, C6 = 1047, D6 = 1175, E6 = 1319, F6 = 1397, G6 = 1568,
  A6 = 1760, B6 = 1976, C7 = 2093, D7 = 2349, E7 = 2637, F7 = 2794, G7 = 3136, A7 = 3520,
};
static const uint16_t Q = 330;   // one beat of Happy Birthday, ms

static const Note T_SILENCE[]  = {END};
static const Note T_TAP[]      = {{4000, 8}, END};
static const Note T_NEXT[]     = {{3000, 10}, {0, 35}, {4000, 10}, END};
static const Note T_PREV[]     = {{4000, 10}, {0, 35}, {3000, 10}, END};
static const Note T_OPEN[]     = {{2000, 30}, {3000, 40}, END};
static const Note T_BACK[]     = {{3000, 30}, {2000, 40}, END};
static const Note T_BIRTHDAY[] = {
  {G5, Q * 3 / 4}, {G5, Q / 4}, {A5, Q}, {G5, Q}, {C6, Q}, {B5, Q * 2},
  {G5, Q * 3 / 4}, {G5, Q / 4}, {A5, Q}, {G5, Q}, {D6, Q}, {C6, Q * 2},
  {G5, Q * 3 / 4}, {G5, Q / 4}, {G6, Q}, {E6, Q}, {C6, Q}, {B5, Q}, {A5, Q * 2},
  {F6, Q * 3 / 4}, {F6, Q / 4}, {E6, Q}, {C6, Q}, {D6, Q}, {C6, Q * 2}, END};
static const Note T_HAT_POP[]  = {{800, 15}, {1600, 15}, {3200, 25}, END};
static const Note T_FROM[]     = {{E6, 120}, {G6, 120}, {C7, 320}, END};
static const Note T_JUMP[]     = {{1200, 14}, {1600, 14}, {2000, 14}, {2400, 18}, END};
static const Note T_SNACK[]    = {{B6, 50}, {E7, 110}, END};
static const Note T_MILESTONE[]= {{E7, 60}, {0, 30}, {E7, 100}, END};
static const Note T_GAME_OVER[]= {{G6, 120}, {E6, 120}, {C6, 120}, {G5, 320}, END};
static const Note T_NEW_BEST[] = {{C6, 100}, {E6, 100}, {G6, 100}, {C7, 160}, {G6, 100}, {C7, 380}, END};
static const Note T_FEED[]     = {{900, 50}, {0, 250}, {900, 50}, {0, 250}, {900, 50}, {0, 250},
                                  {900, 50}, {0, 250}, {900, 50}, {0, 250}, {900, 50}, {0, 600},
                                  {G6, 100}, {C7, 220}, END};   // six noms, then "yum!" when the screen says it
static const Note T_FULL[]     = {{E6, 150}, {0, 60}, {C6, 260}, END};
static const Note T_HUNGRY[]   = {{A6, 140}, {G6, 140}, {F6, 300}, END};
static const Note T_GIGGLE[]   = {{E7, 50}, {0, 40}, {G7, 50}, {0, 40}, {E7, 50}, {0, 40}, {A7, 90}, END};
static const Note T_BATT_WARN[]= {{E6, 100}, {0, 80}, {C6, 220}, END};
static const Note T_BATT_LOW[] = {{E6, 200}, {0, 100}, {E6, 200}, {0, 100}, {A5, 420}, END};
static const Note T_POWER_OFF[]= {{C7, 100}, {G6, 100}, {C6, 260}, END};
static const Note T_PREVIEW[]  = {{C7, 80}, {E7, 140}, END};
static const Note T_RING[]     = {{E7, 60}, {A7, 60}, {E7, 60}, {A7, 60}, {E7, 60}, {A7, 60},
                                  {E7, 60}, {A7, 60}, {0, 450}, END};

static const Note *const TUNES[SND_COUNT] = {
  T_SILENCE, T_TAP, T_NEXT, T_PREV, T_OPEN, T_BACK, T_BIRTHDAY, T_HAT_POP, T_FROM,
  T_JUMP, T_SNACK, T_MILESTONE, T_GAME_OVER, T_NEW_BEST, T_FEED, T_FULL, T_HUNGRY,
  T_GIGGLE, T_BATT_WARN, T_BATT_LOW, T_POWER_OFF, T_PREVIEW, T_RING,
};

struct Request { uint8_t sound; uint16_t duty; };
static QueueHandle_t queue = nullptr;
static volatile bool ringing = false;
static volatile unsigned long ringUntil = 0;
static const uint8_t RES_BITS = 10;

static void out(uint16_t hz, uint16_t duty) {
  if (hz == 0 || duty == 0) { ledcWrite(BUZZER_PIN, 0); return; }
  ledcChangeFrequency(BUZZER_PIN, hz, RES_BITS);
  ledcWrite(BUZZER_PIN, duty);
}

// Waits ms, unless a new request arrives first (then it's in next and true is returned).
static bool waitOrNew(uint32_t ms, Request &next) {
  return ms && xQueueReceive(queue, &next, pdMS_TO_TICKS(ms)) == pdTRUE;
}

static void player(void *) {
  Request r, next;
  bool have = false;
  for (;;) {
    if (!have) xQueueReceive(queue, &r, portMAX_DELAY);
    have = false;
    do {
      for (const Note *n = TUNES[r.sound]; n->ms && !have; n++) {
        uint16_t on = n->ms >= 60 ? n->ms * 85 / 100 : n->ms;
        out(n->hz, r.duty);
        if (waitOrNew(on, next)) { have = true; break; }
        out(0, 0);
        if (waitOrNew(n->ms - on, next)) have = true;
      }
    } while (!have && r.sound == SND_RING && ringing && (long)(ringUntil - millis()) > 0);
    out(0, 0);
    if (r.sound == SND_RING && !have) ringing = false;   // rang out by itself
    if (have) r = next;
  }
}

static void request(Sound s, uint16_t duty) {
  if (!queue) return;
  Request r = {(uint8_t)s, duty};
  xQueueOverwrite(queue, &r);
}

static uint16_t dutyFor(uint8_t level) { return level >= 2 ? SOUND_DUTY_HIGH : level == 1 ? SOUND_DUTY_LOW : 0; }

void soundBegin() {
  ledcAttach(BUZZER_PIN, 2000, RES_BITS);
  ledcWrite(BUZZER_PIN, 0);
  queue = xQueueCreate(1, sizeof(Request));
  xTaskCreate(player, "sound", 2048, nullptr, 2, nullptr);
}

void soundPlay(Sound s) {
  if (settings.sound == 0 || ringing) return;   // a ringing clip keeps ringing
  if (!SOUND_TAP_CLICKS && (s == SND_TAP || s == SND_NEXT || s == SND_PREV)) return;
  request(s, dutyFor(settings.sound));
}

void soundPreview(uint8_t level) { request(level ? SND_PREVIEW : SND_SILENCE, dutyFor(level)); }

void soundRing(unsigned long ms) {
  ringUntil = millis() + ms;
  ringing = true;
  request(SND_RING, SOUND_DUTY_HIGH);
}

void soundRingStop() {
  if (!ringing) return;
  ringing = false;
  request(SND_SILENCE, 0);
}

bool soundRinging() { return ringing; }

void soundStop() {
  ringing = false;
  request(SND_SILENCE, 0);
  delay(20);   // let the player go quiet before the chip sleeps
}
