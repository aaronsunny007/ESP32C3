// Bluetooth LE link to the phone. This is the clip's only connection in the default
// build: the Bag Clip Android app (phone-app/) writes the song, progress and album art,
// and listens for taps on the clip so it can play/pause/skip on the phone.
// Pairing needs the 6-digit PIN shown on the OLED, so everything is encrypted.
// See PROJECT.md ("Bluetooth protocol") for the formats.
#pragma once
#include <Arduino.h>
#include "state.h"

#define BLE_SVC_UUID      "b4c1a000-6f1a-4a8e-9c3e-2f5d7a0e1c00"
#define BLE_SETTINGS_UUID "b4c1a002-6f1a-4a8e-9c3e-2f5d7a0e1c00"  // read/write "brightness=200;dim=8;sleep=5;scroll=3;art=1;sound=2"
#define BLE_CONTROL_UUID  "b4c1a003-6f1a-4a8e-9c3e-2f5d7a0e1c00"  // write toggle | play | pause | next | prev | refresh | ring | ringstop
#define BLE_STATUS_UUID   "b4c1a004-6f1a-4a8e-9c3e-2f5d7a0e1c00"  // read/notify key=value lines
#define BLE_NOW_UUID      "b4c1a005-6f1a-4a8e-9c3e-2f5d7a0e1c00"  // app writes now-playing key=value lines
#define BLE_ART_UUID      "b4c1a006-6f1a-4a8e-9c3e-2f5d7a0e1c00"  // app writes 128-byte 32x32 1-bit album art
#define BLE_BUTTONS_UUID  "b4c1a007-6f1a-4a8e-9c3e-2f5d7a0e1c00"  // clip notifies toggle | play | pause | next | prev | refresh
#define BLE_DATA_UUID     "b4c1a008-6f1a-4a8e-9c3e-2f5d7a0e1c00"  // app writes "kind=reminders|habits|cards|note|weather|steps|get" + lines; read = the section last asked for
#define BLE_EVENT_UUID    "b4c1a009-6f1a-4a8e-9c3e-2f5d7a0e1c00"  // clip notifies findphone | findphonestop | sos | sleeping

void bleBegin();
void bleUpdate();                    // call from loop(): refreshes the status characteristic
// Call from loop(): applies the lists (reminders, habits, flashcards, notes) the phone
// has sent. They are applied here, not in the Bluetooth callback, so a list is never
// half-rewritten while a screen is reading it.
void bleProcessData();
bool bleHasBonds();                  // a phone has paired before
// How often the clip and phone exchange packets. Slower = less battery, slower taps.
enum BleTier : uint8_t { BLE_TIER_FAST, BLE_TIER_IDLE, BLE_TIER_OFF };   // config.h BLE_*_INTERVAL
void bleSetTier(BleTier tier);
const char *bleTierName();           // for the duty report
bool bleSendToPhone(Command c);      // tell the app to play/pause/skip; false if the app isn't listening
// Tell the app something happened on the clip: "findphone", "findphonestop", "sos"
// (ring the phone / send my place to my contact) or "sleeping" (the clip is going to
// sleep on purpose, so the app doesn't call it a forgotten bag). False = nobody listening.
bool bleSendEvent(const char *event);
