// Pins, timings and defaults for the bag clip. Change hardware details here.
#pragma once
#include <Arduino.h>

#define FW_VERSION   "3.4.0"

// Birthday greeting at switch-on (pictures, text and animation: tools/make_oled_panda.py).
// 1 = show it, 0 = skip it and start straight on the normal screens.
#define GREETING_ENABLED 1
// Each greeting screen moves on by itself after this long, even with no tap
// (0 = wait for a tap, as before). A tap or a hold still moves on at once.
#define GREET_AUTO_NEXT_MS 6000UL
#define DEVICE_NAME  "BagClip"     // Bluetooth name, and http://bagclip.local on Wi-Fi
#define MDNS_NAME    "bagclip"

// ---------- Connection mode ----------
// 0 (default): Bluetooth only. The Bag Clip app on your Android phone sends the song,
//              album art and progress; taps on the clip go back to the phone. No Wi-Fi,
//              no hotspot, no Spotify keys, no secrets.h.
// 1:           also turn on Wi-Fi for over-the-air updates, the settings web page and
//              (if Spotify keys are in secrets.h) reading Spotify directly when the app
//              isn't connected. Uses much more battery on the clip and needs secrets.h.
#ifndef WIFI_MODE
#define WIFI_MODE 0
#endif

// ---------- Bluetooth power ----------
// After pairing, the clip asks the phone for a slow connection: one radio exchange every
// 100-150 ms, and the clip may skip up to 4 of them when it has nothing to say.
// Taps still reach the phone within ~150 ms; phone -> clip updates within ~0.75 s.
#define BLE_CONN_MIN_INTERVAL   80   // x 1.25 ms = 100 ms
#define BLE_CONN_MAX_INTERVAL  120   // x 1.25 ms = 150 ms
#define BLE_CONN_LATENCY         4   // connection events the clip may skip
#define BLE_CONN_TIMEOUT       600   // x 10 ms = 6 s without contact = disconnected
#define BLE_ADV_MIN_INTERVAL   400   // x 0.625 ms = 250 ms between adverts while waiting for the phone
#define BLE_ADV_MAX_INTERVAL   800   // x 0.625 ms = 500 ms
#define CPU_MHZ_BLE_ONLY        80   // Bluetooth runs fine at 80 MHz and it saves ~10 mA
// When nothing is playing and the clip hasn't been touched for BLE_IDLE_AFTER_MS, it asks
// the phone for an even slower connection: an exchange every 500 ms, and the clip may skip
// 2 of them. Taps still reach the phone within ~0.5 s; the phone's updates (a song starts,
// Ring my clip) within ~1.5 s. Any touch or a song playing switches back to the fast one.
#define BLE_IDLE_AFTER_MS   15000UL
#define BLE_IDLE_MIN_INTERVAL  400   // x 1.25 ms = 500 ms
#define BLE_IDLE_MAX_INTERVAL  400
#define BLE_IDLE_LATENCY         2
// Radio transmit power in dBm (-12 to +9 on the C3; the chip's default is +9). The phone
// is usually within a metre or two, so +3 is plenty and saves a little on every packet.
// If the clip drops the connection when the phone is in a pocket, try 6 or 9.
#define BLE_TX_POWER_DBM         3

// ---------- Pins (ESP32-C3 SuperMini) ----------
#define OLED_SDA      8
#define OLED_SCL      9
#define TOUCH_PIN     3            // must be GPIO0-5 to wake the C3 from deep sleep
#define TOUCH_DEBUG   1            // 1 = print every touch-pin edge to the Serial Monitor
#define BATT_PIN      4            // ADC1 channel 4. Battery voltage divider midpoint
#define BUZZER_PIN   10            // passive piezo buzzer: GPIO10 -> 100 ohm -> piezo -> GND
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_ADDR     0x3C

// Which OLED is fitted. Both are 128 x 64, so every screen looks the same, the 1.3" one
// just bigger. Wiring is identical (GND, VCC, SCL, SDA).
#define OLED_SSD1306  0            // the 0.96" board (SSD1306 chip)
#define OLED_SH1106   1            // the 1.3" board (SH1106 chip; needs the "Adafruit SH110X" library)
#ifndef OLED_TYPE
#define OLED_TYPE     OLED_SH1106  // the 1.3" screen; change to OLED_SSD1306 for the 0.96" one
                                   // (the wrong one gives a screen full of random dots)
#endif

// ---------- Battery (see PROJECT.md "Battery level") ----------
// 0 until the two 100k resistors (Step B2) are soldered on. Without them GPIO4 floats and
// can read as a flat battery, so the clip would say "Battery low" and sleep on the bench.
// Set to 1 at pre-flight stage 5, together with BATT_CAL.
#define BATT_FITTED      1
// 100k from battery+ to GPIO4, 100k from GPIO4 to GND  ->  ratio (100k+100k)/100k = 2.
#define BATT_DIVIDER     2.0f
// Multiply the reading by this after comparing with a multimeter (e.g. 4.02 V real / 3.95 V shown = 1.018).
#define BATT_CAL         1.000f
#define BATT_MISSING_MV  1500      // below this at the pin*ratio: no divider fitted, hide the icon
#define BATT_USB_MV      4400      // above this we are on USB 5 V (only without the Step B diode)
#define BATT_CRITICAL_MV 3500      // battery mV; minus ~0.3 V across the diode, the 3.3 V regulator browns out below this
#define BATT_READ_MS     5000UL

// ---------- Timing ----------
#define POLL_PLAYING_MS    3500UL  // Wi-Fi mode only: Spotify polling
#define POLL_IDLE_MS      10000UL
#define TAP_WINDOW_MS       400UL  // gap that ends a tap sequence
#define LONG_PRESS_MS      1500UL  // hold to show the info screen
#define INFO_SCREEN_MS     6000UL
#define MENU_TIMEOUT_MS   30000UL  // the menu closes by itself after this long without a touch

// ---------- the panda's day (pet.cpp, drawn in ui.cpp) ----------
// Hours on the phone's clock (24 h; "to" is when it ends). Needs the Bag Clip app to have
// connected once since the clip was switched on; until then the panda is just itself.
#define MORNING_FROM_HOUR  6    // yawns now and then, "Good morning!"
#define MORNING_TO_HOUR   10
#define LUNCH_FROM_HOUR   12    // munches bamboo, "Lunch time!"
#define LUNCH_TO_HOUR     14
#define NIGHT_FROM_HOUR   22    // sleeps in its sleep cap, "Good night"
#define NIGHT_TO_HOUR      6
// The panda's hat depends on the time of day, the season and the week (outfitNow() in pet.cpp,
// hats in outfit_img.h made by tools/make_panda_outfits.py). The day has five slots, each
// starting at the hour below; at night it wears the sleep cap instead. The table in pet.cpp
// says which hat goes with which slot in each season, and every other week it swaps to a
// second set. With no clock yet (the phone hasn't connected since switch-on): no hat.
#define OUTFIT_MORNING_HOUR    6
#define OUTFIT_DAY_HOUR        9
#define OUTFIT_LUNCH_HOUR     12
#define OUTFIT_AFTERNOON_HOUR 14
#define OUTFIT_EVENING_HOUR   18
// Seasons follow the month (spring Mar-May, summer Jun-Aug, autumn Sep-Nov, winter Dec-Feb).
// 1 = southern hemisphere: the seasons are the other way round.
#define SOUTHERN_HEMISPHERE    0
#define PET_HUNGER_ENABLED 1    // 0: the panda never gets hungry
#define HUNGRY_FROM_HOUR   9    // not fed today (menu -> Feed panda): sad and hungry from this hour
#define PAT_SHOW_MS     2500UL  // one tap on the idle panda: it giggles this long
// Now Playing: every DANCE_EVERY_S seconds the album cover makes way for the panda in
// headphones dancing for DANCE_FOR_S seconds (with no cover it dances all the time).
#define DANCE_EVERY_S     15
#define DANCE_FOR_S        5
#define PAUSED_TO_PANDA_MS 10000UL // show the paused track this long, then the panda
// ---------- Sound (piezo buzzer, sound.cpp) ----------
// Menu -> Sound picks Off / Low / High (also in the app). The tunes are in sound.cpp.
#define SOUND_DUTY_LOW      40     // of 1023: quieter (a piezo is loudest at 512, half the time on)
#define SOUND_DUTY_HIGH    512
#define SOUND_TAP_CLICKS     1     // 0: no click on taps and menu moves (the rest still sounds)
#define SOUND_HUNGRY_EVERY_MIN 60  // hungry panda: a sad chirp at most this often
#define RING_MS        20000UL     // "Ring my clip" in the app: ring this long unless the pad is tapped
#define BATT_WARN_PERCENT   15     // a warning beep once when the battery drops to this
#define FRAME_MS             25UL  // ~40 fps cap; one full I2C frame takes ~23 ms at 400 kHz
#define MAX_POLL_FAILURES      5   // then treat as "not playing" so the sleep timer runs
#define STUCK_PAD_RECHECK_S   60   // pad still pressed at sleep time: check again this often
#define SETUP_SLEEP_MS (10UL * 60UL * 1000UL) // never paired (or no Wi-Fi saved in Wi-Fi mode): sleep after 10 min

#define MAX_WIFI_NETWORKS 5

// ---------- Defaults for the settings page (stored in flash once changed) ----------
#define DEFAULT_BRIGHTNESS  200    // OLED contrast 1-255
#define DEFAULT_DIM_SEC       8    // dim the idle panda after this many seconds (0 = never)
#define DEFAULT_SLEEP_MIN     5    // deep sleep after this many minutes with nothing playing (0 = never), even with the phone connected
#define DEFAULT_SCROLL        3    // title scroll speed 1 (slow) - 5 (fast)
#define DEFAULT_SHOW_ART   true    // black-and-white album art thumbnail
#define DEFAULT_SOUND         2    // 0 off, 1 low, 2 high
#define DIM_BRIGHTNESS        1    // contrast used when dimmed
// Saving power while idle (bag_clip.ino):
#define SCREEN_OFF_SEC       60    // seconds after dimming that the screen switches off (0 = stay dim).
                                   // Still connected: a tap turns it back on at once (that tap does
                                   // nothing else), unlike deep sleep, which needs a reconnect.
#define LOOP_IDLE_MS        100    // dimmed or off, the main loop wakes this often (a touch wakes it
                                   // at once through an interrupt), instead of every 5 ms
