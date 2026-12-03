// The menu: hold the pad 1.5 s and let go to open it. In a list, a tap moves to the next
// item and a hold chooses it; inside an item, a hold goes back to the list it came from.
// The list has pages: Music player, Games, My panda, My day, Settings, Info, Power off,
// Exit; choosing "Back" in a page returns to the main list. Untouched for
// MENU_TIMEOUT_MS it closes by itself. Drawing is in ui.cpp; this file is the behaviour.
#pragma once
#include <Arduino.h>
#include "state.h"

// What the main loop has to do after a touch in the menu.
enum MenuAction : uint8_t {
  MENU_NONE,
  MENU_CLOSED,        // the menu closed: redraw the normal screen
  MENU_SEND,          // send menuCommand() to the phone (music player taps)
  MENU_GREETING,      // show the birthday greeting again
  MENU_INFO,          // show the info screen
  MENU_POWER_OFF,     // go to deep sleep (tap to wake)
  MENU_NIGHT_LIGHT,   // switch the night light on (a white screen)
  MENU_FIND_PHONE,    // ring the phone
};

void menuOpen();
bool menuActive();
bool menuTakesPress();        // the dino game: a finger down jumps at once, it isn't counted as a tap
void menuPress();             // finger down (only called when menuTakesPress())
MenuAction menuTaps(int taps);
MenuAction menuHold();
Command menuCommand();        // the command for MENU_SEND
void menuRedraw();            // draw the current menu screen again (something covered it)
// Runs the game and the timeout and draws the current menu screen when one is due.
// Returns MENU_CLOSED when the menu timed out.
MenuAction menuLoop(const AppState &st);
