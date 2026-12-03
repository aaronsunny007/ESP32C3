// Clip-to-clip hello: when a friend's Bag Clip comes past, both clips wave and say hello.
// Each clip keeps advertising its name (menu -> Settings, or the app) while this is on and
// takes a short look around every PEER_SCAN_EVERY_S seconds. Off by default: the radio
// advertising while the phone is connected costs a little battery.
#pragma once
#include <Arduino.h>

void peersBegin();
// Call from loop(). quiet = the clip is idle enough to go looking (nothing playing, no
// menu, screen not in the middle of something).
void peersUpdate(bool quiet);
// True once when another clip has turned up; name is filled in with its name.
bool peersHello(char *name, size_t len);
