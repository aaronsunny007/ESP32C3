// Bamboo stack (menu -> Games -> Bamboo stack): a piece of bamboo slides across the top;
// tap to drop it on the pile. Only the part that lands on the piece below stays, so the
// pile gets narrower until you miss. The game lives here, ui.cpp draws it (uiStack).
#pragma once
#include <Arduino.h>

#define STACK_KEEP     9     // pieces kept for drawing (the ones you can see)
#define STACK_BLOCK_H  6     // how tall each piece is, px
#define STACK_START_W 40     // the first piece
#define PERFECT_PX     1     // a drop this close counts as perfect: nothing is trimmed

struct StackGame {
  enum Phase : uint8_t { READY, RUNNING, OVER } phase = READY;
  struct Piece { uint8_t x, w; };
  Piece pile[STACK_KEEP];    // pile[0] is the lowest one you can see
  uint8_t kept = 0;          // how many of pile[] are in use
  uint16_t placed = 0;       // the score: pieces landed
  float x = 0;               // the sliding piece's left edge
  float dir = 1;             // which way it slides
  float speed = 30;          // px a second
  uint8_t w = STACK_START_W; // the sliding piece's width
  uint8_t perfects = 0;      // perfect drops in a row
  bool lastPerfect = false;
  unsigned long overAt = 0;
  bool newBest = false;
  uint16_t score() const { return placed + perfects; }
};

extern uint16_t stackHighScore;   // kept through deep sleep, lost when switched off

void stackReset(StackGame &g);
void stackTap(StackGame &g);               // start, drop, or play again
void stackUpdate(StackGame &g, uint32_t dtMs);
