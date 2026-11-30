// Flashcards for revision. You type them in the Bag Clip app (one per line,
// "question | answer") and they live in the clip's flash, so they work with the phone
// away. Menu -> Flashcards: tap shows the answer, tap again the next card.
#pragma once
#include <Arduino.h>
#include "config.h"

#define CARD_TEXT 42          // characters per side, including the 0

void cardsBegin();
int  cardCount();
const char *cardQuestion(int i);
const char *cardAnswer(int i);
// "question|answer" lines, one per card. cardsApply replaces the whole set (an empty
// payload clears it); cardsAppend adds to it, so the app can send a long list in pieces
// (one Bluetooth write holds about 500 characters).
bool cardsApply(const String &payload);
bool cardsAppend(const String &payload);
int  cardsShuffleNext(int current);   // a random card that isn't the one on screen
