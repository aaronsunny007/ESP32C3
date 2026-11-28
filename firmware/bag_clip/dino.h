// Panda run (menu -> Panda run): tap to make the panda jump over the bamboo. The game
// logic lives here; ui.cpp draws it (uiDino). (The code still says "dino" and "cactus":
// it started as a dino game.)
#pragma once
#include <Arduino.h>

#define DINO_MAX_CACTI 4
#define DINO_MAX_SNACKS 2
#define SNACK_POINTS 10   // a bamboo leaf caught in the air is worth this much
#define DAY_NIGHT_EVERY 300   // score between day and night
#define RUNNER_W 20       // the panda picture in ui.cpp is this big
#define RUNNER_H 18

// One bamboo clump: one stalk (w = 3) or two (w = 8, the second a little shorter).
struct DinoCactus { float x; uint8_t w, h; bool used; };

// A bamboo leaf floating in the air: jump into it for SNACK_POINTS.
struct DinoSnack { float x; uint8_t h; bool used; };   // h = height of its middle above the ground

struct DinoGame {
  enum Phase : uint8_t { READY, RUNNING, OVER } phase = READY;
  float y = 0;              // height above the ground, px
  float vy = 0;             // px/s, up is positive
  float speed = 0;          // px/s the ground moves
  float distance = 0;       // px run this game
  float nextGap = 0;        // px until the next cactus
  unsigned long overAt = 0; // millis() when the game ended
  DinoCactus cacti[DINO_MAX_CACTI];
  DinoSnack snacks[DINO_MAX_SNACKS];
  float nextSnack = 0;      // px until the next leaf
  uint32_t bonus = 0;       // points from leaves
  unsigned long munchAt = 0;// millis() of the last leaf caught (the panda munches it)
  bool newBest = false;     // this game beat the high score
  uint32_t score() const { return (uint32_t)(distance / 8) + bonus; }
  bool night() const { return (score() / DAY_NIGHT_EVERY) % 2; }
};

extern uint32_t dinoHighScore;   // kept through deep sleep, lost when switched off

void dinoReset(DinoGame &g);
void dinoJump(DinoGame &g);                 // a tap: start, jump, or restart after a game over
void dinoUpdate(DinoGame &g, uint32_t dtMs);
