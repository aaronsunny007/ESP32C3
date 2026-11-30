// Habits: little things to tick off every day (water, read, stretch...). Each one keeps a
// streak of days in a row, and the panda earns outfits as the best streak grows (pet.h).
// The list comes from the app; the clip keeps it in flash.
#pragma once
#include <Arduino.h>
#include "config.h"

struct Habit {
  char     label[13];
  uint16_t streak;      // days in a row, up to and including today
  uint16_t best;        // longest run ever
  int32_t  lastDay;     // day number (days since 1970) it was last ticked, -1 = never
};

void habitsBegin();
int  habitCount();                   // how many slots have a label
bool habitGet(int i, Habit &out);
bool habitDoneToday(int i);
bool habitTick(int i);               // true if this tick was the first one today
bool habitTickByLabel(const char *label);
uint16_t habitBestStreak();          // the longest current streak of any habit
// "0=Water" lines, one per slot; an empty label clears the slot (its streak goes too).
bool habitsApply(const String &payload);
String habitsToString();
