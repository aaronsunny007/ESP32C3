// Notes and hearts from the family. Someone opens the Bag Clip app, picks who they are
// and sends a line: the clip shows it with hearts floating up and keeps the last few in
// flash, so you can read them again from menu -> Notes.
#pragma once
#include <Arduino.h>
#include "config.h"

struct Note {
  char     from[13];
  char     text[61];
  bool     heart;        // a heart was sent with it
  uint32_t at;           // the clip's clock in seconds when it arrived (0 = unknown)
  bool     read;
};

void notesBegin();
int  noteCount();
bool noteGet(int i, Note &out);          // 0 = newest
// "from=Mum\ntext=Have a lovely day\nheart=1". Returns false if there was no text.
bool noteAdd(const String &payload);
void notesMarkRead();
int  notesUnread();
uint32_t notesVersion();     // goes up every time a note arrives (the loop shows the new one)
