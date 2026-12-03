#include "stack.h"
#include "config.h"
#include "sound.h"

RTC_DATA_ATTR uint16_t stackHighScore = 0;

static const int SCREEN_W = SCREEN_WIDTH;
static const float SPEED_START = 34, SPEED_STEP = 2.0f, SPEED_MAX = 95;

void stackReset(StackGame &g) {
  g = StackGame();
  g.pile[0] = {(uint8_t)((SCREEN_W - STACK_START_W) / 2), STACK_START_W};
  g.kept = 1;
  g.w = STACK_START_W;
  g.x = 0;
  g.dir = 1;
  g.speed = SPEED_START;
  g.phase = StackGame::READY;
}

// Puts the sliding piece on the pile, trimmed to the part that actually landed.
static void drop(StackGame &g) {
  const StackGame::Piece &top = g.pile[g.kept - 1];
  int myX = (int)(g.x + 0.5f);
  int left = max(myX, (int)top.x);
  int right = min(myX + g.w, top.x + top.w);
  int overlap = right - left;
  if (overlap <= 0) {                                  // missed the pile
    g.phase = StackGame::OVER;
    g.overAt = millis();
    g.newBest = g.score() > stackHighScore;
    if (g.newBest) stackHighScore = g.score();
    soundPlay(g.newBest ? SND_NEW_BEST : SND_GAME_OVER);
    return;
  }
  bool perfect = abs(myX - (int)top.x) <= PERFECT_PX && g.w == top.w;
  if (perfect) { left = top.x; overlap = top.w; g.perfects++; }
  else g.perfects = 0;
  g.lastPerfect = perfect;
  g.placed++;
  if (g.kept == STACK_KEEP) {                          // the pile scrolls: drop the lowest
    for (int i = 0; i < STACK_KEEP - 1; i++) g.pile[i] = g.pile[i + 1];
    g.kept--;
  }
  g.pile[g.kept++] = {(uint8_t)left, (uint8_t)overlap};
  g.w = overlap;
  g.speed = min(SPEED_MAX, g.speed + SPEED_STEP);
  g.x = g.dir > 0 ? 0 : SCREEN_W - g.w;                // the next piece comes in from a side
  g.dir = -g.dir;
  soundPlay(perfect ? SND_SNACK : SND_TAP);
  if (g.placed % 10 == 0) soundPlay(SND_MILESTONE);
}

void stackTap(StackGame &g) {
  switch (g.phase) {
    case StackGame::READY:
      g.phase = StackGame::RUNNING;
      break;
    case StackGame::RUNNING:
      drop(g);
      break;
    case StackGame::OVER:
      if (millis() - g.overAt > 600) stackReset(g);    // a moment to read the score
      break;
  }
}

void stackUpdate(StackGame &g, uint32_t dtMs) {
  if (g.phase != StackGame::RUNNING) return;
  float dt = min(dtMs, (uint32_t)80) / 1000.0f;
  g.x += g.dir * g.speed * dt;
  if (g.x <= 0) { g.x = 0; g.dir = 1; }
  if (g.x + g.w >= SCREEN_W) { g.x = SCREEN_W - g.w; g.dir = -1; }
}
