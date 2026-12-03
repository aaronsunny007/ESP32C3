#include "cards.h"
#include <Preferences.h>

static Preferences store;
struct Card { char q[CARD_TEXT], a[CARD_TEXT]; };
static Card cards[CARD_SLOTS];
static int count = 0;

void cardsBegin() {
  store.begin("cards", false);
  count = min<int>(store.getUChar("n", 0), CARD_SLOTS);
  size_t got = store.getBytes("list", cards, sizeof(cards));
  if (got != sizeof(cards)) { memset(cards, 0, sizeof(cards)); count = 0; }
}

int cardCount() { return count; }
const char *cardQuestion(int i) { return (i >= 0 && i < count) ? cards[i].q : ""; }
const char *cardAnswer(int i)   { return (i >= 0 && i < count) ? cards[i].a : ""; }

static bool addLines(const String &payload) {
  int start = 0;
  bool ok = true;
  while (start < (int)payload.length() && count < CARD_SLOTS) {
    int end = payload.indexOf('\n', start);
    if (end < 0) end = payload.length();
    String line = payload.substring(start, end);
    start = end + 1;
    line.trim();
    if (line.isEmpty()) continue;
    int bar = line.indexOf('|');
    String q = bar < 0 ? line : line.substring(0, bar);
    String a = bar < 0 ? String() : line.substring(bar + 1);
    q.trim(); a.trim();
    if (q.isEmpty()) continue;
    if ((int)q.length() > CARD_TEXT - 1 || (int)a.length() > CARD_TEXT - 1) ok = false;
    strlcpy(cards[count].q, q.c_str(), CARD_TEXT);
    strlcpy(cards[count].a, a.c_str(), CARD_TEXT);
    count++;
  }
  if (start < (int)payload.length()) ok = false;   // ran out of room: cards were left out
  store.putBytes("list", cards, sizeof(cards));
  store.putUChar("n", (uint8_t)count);
  return ok;
}

bool cardsApply(const String &payload) {
  memset(cards, 0, sizeof(cards));
  count = 0;
  return addLines(payload);
}

bool cardsAppend(const String &payload) { return addLines(payload); }

int cardsShuffleNext(int current) {
  if (count <= 1) return 0;
  int next = esp_random() % (count - 1);
  return next >= current ? next + 1 : next;
}
