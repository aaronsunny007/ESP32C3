#include "sound.h"
#include "config.h"
#include "settings.h"
#include "pet.h"   // the clock, for the silent hours

// A tune is a list of notes: pitch in Hz (0 = a rest) and length in ms, ending with {0, 0}.
// Notes of 60 ms or more get a short gap at the end so repeated notes sound separate.
// A piezo is loudest around 2-4 kHz and quiet below 1 kHz, so the tunes sit high.
struct Note { uint16_t hz, ms; };
#define END {0, 0}

// note pitches (Hz); N_ because names like A5 are taken (analog pins)
enum : uint16_t {
  N_G5 = 784, N_A5 = 880, N_B5 = 988, N_C6 = 1047, N_D6 = 1175, N_E6 = 1319, N_F6 = 1397, N_G6 = 1568,
  N_A6 = 1760, N_B6 = 1976, N_C7 = 2093, N_D7 = 2349, N_E7 = 2637, N_F7 = 2794, N_G7 = 3136, N_A7 = 3520,
};
static const uint16_t Q = 330;   // one beat of Happy Birthday, ms

static const Note T_SILENCE[]  = {END};
static const Note T_TAP[]      = {{4000, 8}, END};
static const Note T_NEXT[]     = {{3000, 10}, {0, 35}, {4000, 10}, END};
static const Note T_PREV[]     = {{4000, 10}, {0, 35}, {3000, 10}, END};
static const Note T_OPEN[]     = {{2000, 30}, {3000, 40}, END};
static const Note T_BACK[]     = {{3000, 30}, {2000, 40}, END};
static const Note T_BIRTHDAY[] = {
  {N_G5, Q * 3 / 4}, {N_G5, Q / 4}, {N_A5, Q}, {N_G5, Q}, {N_C6, Q}, {N_B5, Q * 2},
  {N_G5, Q * 3 / 4}, {N_G5, Q / 4}, {N_A5, Q}, {N_G5, Q}, {N_D6, Q}, {N_C6, Q * 2},
  {N_G5, Q * 3 / 4}, {N_G5, Q / 4}, {N_G6, Q}, {N_E6, Q}, {N_C6, Q}, {N_B5, Q}, {N_A5, Q * 2},
  {N_F6, Q * 3 / 4}, {N_F6, Q / 4}, {N_E6, Q}, {N_C6, Q}, {N_D6, Q}, {N_C6, Q * 2}, END};
static const Note T_HAT_POP[]  = {{800, 15}, {1600, 15}, {3200, 25}, END};
static const Note T_FROM[]     = {{N_E6, 120}, {N_G6, 120}, {N_C7, 320}, END};
static const Note T_JUMP[]     = {{1200, 14}, {1600, 14}, {2000, 14}, {2400, 18}, END};
static const Note T_SNACK[]    = {{N_B6, 50}, {N_E7, 110}, END};
static const Note T_MILESTONE[]= {{N_E7, 60}, {0, 30}, {N_E7, 100}, END};
static const Note T_GAME_OVER[]= {{N_G6, 120}, {N_E6, 120}, {N_C6, 120}, {N_G5, 320}, END};
static const Note T_NEW_BEST[] = {{N_C6, 100}, {N_E6, 100}, {N_G6, 100}, {N_C7, 160}, {N_G6, 100}, {N_C7, 380}, END};
static const Note T_FEED[]     = {{900, 50}, {0, 250}, {900, 50}, {0, 250}, {900, 50}, {0, 250},
                                  {900, 50}, {0, 250}, {900, 50}, {0, 250}, {900, 50}, {0, 600},
                                  {N_G6, 100}, {N_C7, 220}, END};   // six noms, then "yum!" when the screen says it
static const Note T_FULL[]     = {{N_E6, 150}, {0, 60}, {N_C6, 260}, END};
static const Note T_HUNGRY[]   = {{N_A6, 140}, {N_G6, 140}, {N_F6, 300}, END};
static const Note T_GIGGLE[]   = {{N_E7, 50}, {0, 40}, {N_G7, 50}, {0, 40}, {N_E7, 50}, {0, 40}, {N_A7, 90}, END};
static const Note T_BATT_WARN[]= {{N_E6, 100}, {0, 80}, {N_C6, 220}, END};
static const Note T_BATT_LOW[] = {{N_E6, 200}, {0, 100}, {N_E6, 200}, {0, 100}, {N_A5, 420}, END};
static const Note T_POWER_OFF[]= {{N_C7, 100}, {N_G6, 100}, {N_C6, 260}, END};
static const Note T_PREVIEW[]  = {{N_C7, 80}, {N_E7, 140}, END};
// Reminders and the rest of the new alerts.
static const Note T_REMINDER[] = {{N_C7, 90}, {0, 50}, {N_E7, 90}, {0, 50}, {N_C7, 140}, END};
static const Note T_BEDTIME[]  = {{N_G6, 200}, {N_E6, 200}, {N_C6, 420}, END};
static const Note T_DONE[]     = {{N_E7, 60}, {N_A7, 120}, END};
static const Note T_NOTE_IN[]  = {{N_C7, 70}, {N_E7, 70}, {N_G7, 70}, {N_E7, 70}, {N_A7, 200}, END};
static const Note T_HELLO[]    = {{N_E6, 90}, {N_G6, 90}, {N_C7, 90}, {N_G6, 90}, {N_C7, 220}, END};
static const Note T_GOAL[]     = {{N_C6, 90}, {N_E6, 90}, {N_G6, 90}, {N_C7, 90}, {N_E7, 90},
                                  {N_G7, 200}, {0, 60}, {N_C7, 100}, {N_G7, 300}, END};
static const Note T_LEAVE[]    = {{N_A7, 120}, {0, 60}, {N_A7, 120}, {0, 60}, {N_A7, 120}, {0, 400}, END};
static const Note T_SOS[]      = {{N_A7, 90}, {0, 60}, {N_A7, 90}, {0, 60}, {N_A7, 90}, {0, 150},
                                  {N_A7, 240}, {0, 60}, {N_A7, 240}, {0, 60}, {N_A7, 240}, {0, 300}, END};
static const Note T_FIND[]     = {{N_C7, 80}, {N_G7, 80}, {N_C7, 80}, {N_G7, 80}, {0, 250}, END};
static const Note T_BR_IN[]    = {{N_C6, 70}, {N_E6, 70}, {N_G6, 90}, END};
static const Note T_BR_OUT[]   = {{N_G6, 70}, {N_E6, 70}, {N_C6, 90}, END};

static const Note T_RING[]     = {{N_E7, 60}, {N_A7, 60}, {N_E7, 60}, {N_A7, 60}, {N_E7, 60}, {N_A7, 60},
                                  {N_E7, 60}, {N_A7, 60}, {0, 450}, END};

static const Note *const TUNES[SND_COUNT] = {
  T_SILENCE, T_TAP, T_NEXT, T_PREV, T_OPEN, T_BACK, T_BIRTHDAY, T_HAT_POP, T_FROM,
  T_JUMP, T_SNACK, T_MILESTONE, T_GAME_OVER, T_NEW_BEST, T_FEED, T_FULL, T_HUNGRY,
  T_GIGGLE, T_BATT_WARN, T_BATT_LOW, T_POWER_OFF, T_PREVIEW, T_RING,
  T_REMINDER, T_BEDTIME, T_DONE, T_NOTE_IN, T_HELLO, T_GOAL, T_LEAVE, T_SOS, T_FIND,
  T_BR_IN, T_BR_OUT,
};

struct Request { uint8_t sound; uint16_t duty; };
static QueueHandle_t queue = nullptr;
static volatile bool ringing = false;
static volatile unsigned long ringUntil = 0;
static const uint8_t RES_BITS = 10;

static void out(uint16_t hz, uint16_t duty) {
#if BUZZER_ACTIVE
  // An active buzzer has its own oscillator inside, so the pitch is whatever it is and all
  // we can do is switch it on and off. The tunes come out as their rhythm (config.h).
  digitalWrite(BUZZER_PIN, (hz && duty) ? HIGH : LOW);
#else
  if (hz == 0 || duty == 0) { ledcWrite(BUZZER_PIN, 0); return; }
  ledcChangeFrequency(BUZZER_PIN, hz, RES_BITS);
  ledcWrite(BUZZER_PIN, duty);
#endif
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
#if BUZZER_ACTIVE
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
#else
  ledcAttach(BUZZER_PIN, 2000, RES_BITS);
  ledcWrite(BUZZER_PIN, 0);
#endif
  queue = xQueueCreate(1, sizeof(Request));
  xTaskCreate(player, "sound", 2048, nullptr, 2, nullptr);
}

// Silent hours (menu -> Settings -> Silent hours, or the app): between those two hours
// alerts flash the screen instead of beeping. Needs the phone's clock; without it the
// clip behaves as if it were daytime.
bool soundQuietNow() {
  if (!settings.quietHours) return false;
  int h = clockHour();
  if (h < 0) return false;
  uint8_t from = settings.quietFrom, to = settings.quietTo;
  if (from == to) return false;
  return from < to ? (h >= from && h < to) : (h >= from || h < to);
}

void soundPlay(Sound s) {
  if (settings.sound == 0 || ringing) return;   // a ringing clip keeps ringing
  if (!SOUND_TAP_CLICKS && (s == SND_TAP || s == SND_NEXT || s == SND_PREV)) return;
  // Silent hours quieten the day-to-day sounds, but not the ones you need to hear.
  if (soundQuietNow() && s != SND_SOS && s != SND_BATT_LOW && s != SND_BATT_WARN &&
      s != SND_POWER_OFF) return;
  request(s, dutyFor(settings.sound));
}

bool soundAlert(Sound s) {
  bool mustHear = s == SND_SOS || s == SND_BATT_LOW;
  if ((settings.sound == 0 || soundQuietNow()) && !mustHear)
    return false;                               // the caller flashes the screen instead
  if (ringing) return true;
  request(s, dutyFor(mustHear && settings.sound == 0 ? 2 : settings.sound));
  return true;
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
