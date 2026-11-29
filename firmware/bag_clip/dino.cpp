#include "dino.h"
#include "sound.h"

// Distances are pixels on the 128x64 screen; times in seconds.
static const float JUMP_SPEED   = 255.0f;   // px/s up: a jump about 36 px high, 0.6 s long
static const float GRAVITY      = 900.0f;   // px/s^2
static const float START_SPEED  = 70.0f;    // px/s
static const float MAX_SPEED    = 150.0f;
static const float SPEED_UP     = 2.5f;     // px/s faster every second
static const float DINO_X = 8, DINO_W = RUNNER_W; // the panda's box (ui.cpp draws it there)
static const float RESTART_MS = 600;        // a game over ignores taps this long

RTC_DATA_ATTR uint32_t dinoHighScore = 0;

static float randomGap(float speed) { return 55 + speed * 0.4f + (float)(esp_random() % 70); }
static float snackGap() { return 180 + (float)(esp_random() % 220); }   // px between leaves

void dinoReset(DinoGame &g) {
  g = DinoGame();
  g.speed = START_SPEED;
  g.nextGap = 60;
  g.nextSnack = 150;
}

void dinoJump(DinoGame &g) {
  if (g.phase == DinoGame::READY) { dinoReset(g); g.phase = DinoGame::RUNNING; }
  if (g.phase == DinoGame::OVER) {
    if (millis() - g.overAt < RESTART_MS) return;
    dinoReset(g);
    g.phase = DinoGame::RUNNING;
    soundPlay(SND_OPEN);
    return;
  }
  if (g.y <= 0.01f) { g.vy = JUMP_SPEED; soundPlay(SND_JUMP); }   // only from the ground
}

void dinoUpdate(DinoGame &g, uint32_t dtMs) {
  if (g.phase != DinoGame::RUNNING) return;
  float dt = (dtMs > 50 ? 50 : dtMs) / 1000.0f;   // a long frame never teleports a cactus
  uint32_t scoreBefore = g.score();
  g.speed = g.speed + SPEED_UP * dt;
  if (g.speed > MAX_SPEED) g.speed = MAX_SPEED;
  float step = g.speed * dt;
  g.distance += step;

  // the panda
  if (g.y > 0 || g.vy > 0) {
    g.vy -= GRAVITY * dt;
    g.y += g.vy * dt;
    if (g.y < 0) { g.y = 0; g.vy = 0; }
  }

  // the cacti
  g.nextGap -= step;
  for (auto &c : g.cacti) {
    if (!c.used) continue;
    c.x -= step;
    if (c.x + c.w < 0) c.used = false;
  }
  if (g.nextGap <= 0) {
    for (auto &c : g.cacti) {
      if (c.used) continue;
      c.used = true;
      c.x = 128;
      c.w = (esp_random() % 3 == 0) ? 8 : 3;   // a pair of stalks now and then
      c.h = 10 + esp_random() % 7;
      break;
    }
    g.nextGap = randomGap(g.speed);
  }

  // the leaves in the air
  g.nextSnack -= step;
  for (auto &s : g.snacks) {
    if (!s.used) continue;
    s.x -= step;
    if (s.x + 6 < 0) s.used = false;
  }
  if (g.nextSnack <= 0) {
    for (auto &s : g.snacks) {
      if (s.used) continue;
      s.used = true;
      s.x = 128;
      s.h = 26 + esp_random() % 11;   // always above a standing panda: you have to jump
      break;
    }
    g.nextSnack = snackGap();
  }

  // a hit: the panda's box (a little smaller than the drawing) against each bamboo
  float dinoBottom = g.y, dinoTop = g.y + RUNNER_H - 3;
  for (auto &s : g.snacks) {          // a leaf caught: points, and the panda munches it
    if (!s.used) continue;
    bool overlapX = s.x < DINO_X + DINO_W - 2 && s.x + 6 > DINO_X + 2;
    bool overlapY = dinoBottom < s.h + 2 && dinoTop + 2 > s.h - 2;
    if (overlapX && overlapY) {
      s.used = false;
      g.bonus += SNACK_POINTS;
      g.munchAt = millis();
      soundPlay(SND_SNACK);
    }
  }
  if (g.score() / 100 > scoreBefore / 100) soundPlay(SND_MILESTONE);   // every 100 points
  for (auto &c : g.cacti) {
    if (!c.used) continue;
    bool overlapX = c.x < DINO_X + DINO_W - 3 && c.x + c.w > DINO_X + 3;
    bool overlapY = dinoBottom < c.h - 1 && dinoTop > 0;
    if (overlapX && overlapY) {
      g.phase = DinoGame::OVER;
      g.overAt = millis();
      g.newBest = g.score() > dinoHighScore && dinoHighScore > 0;   // not on the very first game
      if (g.score() > dinoHighScore) dinoHighScore = g.score();
      soundPlay(g.newBest ? SND_NEW_BEST : SND_GAME_OVER);
      return;
    }
  }
}
