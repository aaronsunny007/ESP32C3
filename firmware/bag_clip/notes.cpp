#include "notes.h"
#include "state.h"
#include <Preferences.h>
#include <time.h>

static Preferences store;
static Note notes[NOTE_SLOTS];
static int count = 0;
static volatile uint32_t version = 0;

static void save() {
  store.putBytes("list", notes, sizeof(notes));
  store.putUChar("n", (uint8_t)count);
}

void notesBegin() {
  store.begin("notes", false);
  count = min<int>(store.getUChar("n", 0), NOTE_SLOTS);
  if (store.getBytes("list", notes, sizeof(notes)) != sizeof(notes)) {
    memset(notes, 0, sizeof(notes));
    count = 0;
  }
}

int noteCount() { return count; }

bool noteGet(int i, Note &out) {
  if (i < 0 || i >= count) return false;
  out = notes[i];
  return true;
}

bool noteAdd(const String &payload) {
  Note n;
  memset(&n, 0, sizeof(n));
  String from, text;
  int start = 0;
  while (start < (int)payload.length()) {
    int end = payload.indexOf('\n', start);
    if (end < 0) end = payload.length();
    String line = payload.substring(start, end);
    start = end + 1;
    int eq = line.indexOf('=');
    if (eq <= 0) continue;
    String k = line.substring(0, eq), v = line.substring(eq + 1);
    if (k == "from")       from = v;
    else if (k == "text")  text = v;
    else if (k == "heart") n.heart = v.toInt() == 1;
  }
  text.trim();
  if (text.isEmpty() && !n.heart) return false;
  if (text.isEmpty()) text = "<3";
  toDisplayable(from.c_str(), n.from, sizeof(n.from));
  toDisplayable(text.c_str(), n.text, sizeof(n.text));
  n.at = (uint32_t)time(nullptr);
  n.read = false;
  // newest first; the oldest drops off the end
  for (int i = min(count, NOTE_SLOTS - 1); i > 0; i--) notes[i] = notes[i - 1];
  notes[0] = n;
  count = min(count + 1, NOTE_SLOTS);
  version++;
  save();
  return true;
}

void notesMarkRead() {
  bool changed = false;
  for (int i = 0; i < count; i++) if (!notes[i].read) { notes[i].read = true; changed = true; }
  if (changed) save();
}

int notesUnread() {
  int n = 0;
  for (int i = 0; i < count; i++) if (!notes[i].read) n++;
  return n;
}

uint32_t notesVersion() { return version; }
