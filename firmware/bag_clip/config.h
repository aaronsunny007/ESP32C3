// Pins, timings and defaults for the bag clip. Change hardware details here.
#pragma once
#include <Arduino.h>

#define FW_VERSION   "3.3.0"

// Birthday greeting at switch-on (pictures, text and animation: tools/make_oled_panda.py).
// 1 = show it, 0 = skip it and start straight on the normal screens.
#define GREETING_ENABLED 1
#define DEVICE_NAME  "BagClip"     // Bluetooth name, and http://bagclip.local on Wi-Fi
#define MDNS_NAME    "bagclip"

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
// A third, slowest tier for when the screen is off: a tap with the screen off does nothing
// but turn it back on, so a slower link costs nothing noticeable.
#define BLE_OFF_MIN_INTERVAL   800   // x 1.25 ms = 1 s
#define BLE_OFF_MAX_INTERVAL   800
#define BLE_OFF_LATENCY          4   // may skip 4 -> ~5 s between exchanges
// Serial duty-cycle report, for working out where the battery actually goes (0 = off).
#define DUTY_REPORT_MS     10000UL
// Radio transmit power in dBm (-12 to +9 on the C3; the chip's default is +9). The phone
// is usually within a metre or two, so +3 is plenty and saves a little on every packet.
// If the clip drops the connection when the phone is in a pocket, try 6 or 9.
#define BLE_TX_POWER_DBM         3

// ---------- Pins (ESP32-C3 SuperMini) ----------
// ---------- Bench test without a breadboard ----------
// The board has only one 3.3 V pin and one G pin, and the screen needs both, so the touch
// pad normally has to share them through a breadboard. If you haven't got one, the pad can
// be powered from two spare pins instead: it draws a couple of milliamps, which a GPIO
// supplies easily. Wire TTP223 VCC to TOUCH_VCC_PIN, its GND to TOUCH_GND_PIN and its I/O
// to TOUCH_PIN, and nothing has to share anything.
//   -1 = off (the normal wiring: VCC to 3.3 V, GND to G)
// Use pins 0-5 only: those keep their level through deep sleep, so a tap can still wake
// the clip. Don't touch the pad for the first half second after switching on - the TTP223
// calibrates itself then, and a finger on it at that moment makes it ignore your taps.
#ifndef TOUCH_VCC_PIN              // (or pass -DTOUCH_VCC_PIN=5 to the compiler)
#define TOUCH_VCC_PIN   -1         // -1 = off: the pad is powered from the board's 3V3/G (what the
                                   // bench proved on 2 Dec, and the pad then stays alive in deep sleep).
                                   // Set to 5 (with TOUCH_GND_PIN 1) for the no-breadboard bench trick.
#endif
#ifndef TOUCH_GND_PIN
#define TOUCH_GND_PIN   -1         // -1 = off (see TOUCH_VCC_PIN)
#endif
#define TOUCH_WARMUP_MS 500        // the TTP223's own calibration time after power-up

#define OLED_SDA      8
#define OLED_SCL      9
#define TOUCH_PIN     3            // must be GPIO0-5 to wake the C3 from deep sleep
#define TOUCH_DEBUG   1            // 1 = print every touch-pin edge to the Serial Monitor
#define BATT_PIN      4            // ADC1 channel 4. Battery voltage divider midpoint
#define BUZZER_PIN   10            // passive piezo buzzer: GPIO10 -> 100 ohm -> piezo -> GND
// 1 = the buzzer you have is an ACTIVE one (a sealed module that makes its own tone, so it
// only knows on and off). The tunes still play, but as their rhythm on that one note, and
// Low and High sound the same. 0 = a passive piezo disc or "passive buzzer", which plays
// the tunes properly. Either way the wiring is the same.
#ifndef BUZZER_ACTIVE
#define BUZZER_ACTIVE 0
#endif
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_ADDR     0x3C

// Which OLED is fitted. Both are 128 x 64, so every screen looks the same, the 1.3" one
// just bigger.
// WIRING IS NOT THE SAME: go by the labels printed on YOUR board. The 0.96" boards in this
// project read GND, VCC, SCL, SDA; the 1.3" SH1106 in hand reads VCC, GND, SCK, SDA -- so
// the first two pins are swapped and SCL is called SCK. Getting this wrong can kill the
// board or the screen.
#define OLED_SSD1306  0            // the 0.96" board (SSD1306 chip)
#define OLED_SH1106   1            // the 1.3" board (SH1106 chip; needs the "Adafruit SH110X" library)
#ifndef OLED_TYPE
#define OLED_TYPE     OLED_SH1106  // the screen we actually have; change to OLED_SSD1306 for the 0.96"
#endif

// ---------- Battery (see PROJECT.md "Battery level") ----------
// 0 until the two 100k resistors (Step B2) are soldered on. Without them GPIO4 floats and
// can read as a flat battery, so the clip would say "Battery low" and sleep on the bench.
// Set to 1 at pre-flight stage 5, together with BATT_CAL.
#ifndef BATT_FITTED            // -DBATT_FITTED=1 lets the host tests exercise the battery code
#define BATT_FITTED      0
#endif
// 100k from battery+ to GPIO4, 100k from GPIO4 to GND  ->  ratio (100k+100k)/100k = 2.
#define BATT_DIVIDER     2.0f
// Multiply the reading by this after comparing with a multimeter (e.g. 4.02 V real / 3.95 V shown = 1.018).
#define BATT_CAL         1.000f
#define BATT_MISSING_MV  1500      // below this at the pin*ratio: no divider fitted, hide the icon
#define BATT_USB_MV      4400      // above this we are on USB 5 V (only without the Step B diode)
// Battery mV at which the clip sleeps to protect itself. The real floor is the C3's
// brownout (~2.95 V) + the regulator's dropout (~0.15 V) + the Schottky drop (0.25-0.35 V)
// + the cell's own sag under a ~100 mA radio burst, i.e. about 3.4-3.6 V -- so 3500 left no
// margin and a burst would reset the chip instead of sleeping cleanly.
// PROVISIONAL: measure the real brownout at pre-flight stage 5 (note the cell voltage where
// 3V3 drops below 3.0 V) and set this 100 mV above it.
#define BATT_CRITICAL_MV 3600
#define BATT_READ_MS     5000UL

// ---------- Timing ----------
#define TAP_WINDOW_MS       400UL  // gap that ends a tap sequence
#define LONG_PRESS_MS      1500UL  // hold to open the menu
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
// The panda's hat depends on the time of day, the season and the week (hatNow() in pet.cpp,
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


// ---------- Touch pad gestures ----------
// On the normal screens a hold shows a meter and does what it says when you let go:
//   1.5 s -> the menu     3 s -> ring my phone     5 s -> SOS (a 5 s countdown you can cancel)
// Inside the menu a hold still chooses / goes back at LONG_PRESS_MS, as before.
#define HOLD_MENU_MS      1500UL
#define HOLD_PHONE_MS     3000UL
#define HOLD_SOS_MS       5000UL
#define SOS_COUNTDOWN_S      5     // tap during this to call it off
#define FIND_PHONE_MS    30000UL   // how long the clip shows "Ringing your phone"
// Triple-tap on the idle panda: the night light (a white screen to find things in the dark).
// A white OLED draws about 30 mA, so it switches itself off after this long.
#define NIGHT_LIGHT_MS  120000UL

// ---------- Reminders (water, medicine, stretch, bedtime; edit them in the app) ----------
#define REMINDER_SLOTS       8
#define REMINDER_SHOW_MS 30000UL   // on screen this long, then it counts as missed
#define REMINDER_WAKE_MAX_S (6UL * 3600UL)   // the clip wakes from sleep for a reminder up to this far ahead
#define HABIT_SLOTS          6     // things to tick off daily (read, water, ...)
#define CARD_SLOTS          20     // flashcards sent from the app
#define NOTE_SLOTS           5     // notes from family, newest first
#define NOTE_SHOW_MS     20000UL   // a new note stays on the screen this long

// ---------- "You forgot your bag!" ----------
// The clip beeps (or flashes, in silent hours) when the phone walks away, and the app
// beeps on the phone. Only while the clip is awake: asleep its Bluetooth is off, so set
// "Sleep after" to 0 (never) in the app if you want the alert all the time.
#define LEAVE_ALERT_MS   15000UL   // how long the clip calls for you
#define LEAVE_GRACE_MS    3000UL   // a blip in the link this short doesn't count

// ---------- Steps ----------
#define DEFAULT_STEP_GOAL 6000     // the panda dances when you reach it
// 1 = an MPU6050 motion sensor is wired to the same I2C pins (see PROJECT.md "Step
// counter on the clip"); 0 = the step count comes from the phone.
#ifndef STEP_SENSOR
#define STEP_SENSOR 0
#endif
#define MPU_ADDR          0x68
#define STEP_MIN_MS        250     // at most 4 steps a second
#define STEP_THRESHOLD    1.18f    // g, above this on the way up counts as a step

// ---------- Clip-to-clip hello ----------
// Two clips that pass each other say hello. The clip keeps advertising while this is on
// (a little more battery) and looks around for PEER_SCAN_S every PEER_SCAN_EVERY_S.
#define PEER_SCAN_EVERY_S  120
#define PEER_SCAN_S          3
#define PEER_QUIET_MIN      15     // don't say hello to the same clip again for this long
#define PEER_SHOW_MS    8000UL

// ---------- Breathing exercise (menu -> Breathe) ----------
#define BREATHE_IN_MS    4000UL
#define BREATHE_HOLD_MS  2000UL
#define BREATHE_OUT_MS   6000UL

// ---------- Defaults for the settings page (stored in flash once changed) ----------
#define DEFAULT_BRIGHTNESS  200    // OLED contrast 1-255
#define DEFAULT_DIM_SEC       5    // dim the idle panda after this many seconds (0 = never)
// Deep sleep after this many minutes with nothing playing (0 = never), even with the phone
// connected. 1 rather than 5: deep sleep costs roughly 200x less than sitting idle, and the
// app reconnects a second or two after a tap, so this is the biggest single battery win
// available without leaving the stock Arduino core.
#define DEFAULT_SLEEP_MIN     1
#define DEFAULT_SCROLL        3    // title scroll speed 1 (slow) - 5 (fast)
#define DEFAULT_SHOW_ART   true    // black-and-white album art thumbnail
#define DEFAULT_SOUND         2    // 0 off, 1 low, 2 high
#define DIM_BRIGHTNESS        1    // contrast used when dimmed
#define DEFAULT_QUIET      true    // silent hours: alerts flash the screen instead of beeping
#define DEFAULT_QUIET_FROM   22    // from this hour (24 h)
#define DEFAULT_QUIET_TO      7    // until this hour
#define DEFAULT_LEAVE_ALERT true   // "You forgot your bag!" when the phone walks off
#define DEFAULT_PEER_HELLO false   // clip-to-clip hello (keeps the radio advertising)
#define DEFAULT_SOS        true    // hold 5 s for SOS
#define DEFAULT_CLIP_NAME  DEVICE_NAME   // the name other clips (and your phone) see
// Saving power while idle (bag_clip.ino):
#define SCREEN_OFF_SEC       20    // seconds after dimming that the screen switches off (0 = stay dim).
                                   // Still connected: a tap turns it back on at once (that tap does
                                   // nothing else), unlike deep sleep, which needs a reconnect.
#define LOOP_IDLE_MS        100    // dimmed or off, the main loop wakes this often (a touch wakes it
                                   // at once through an interrupt), instead of every 5 ms

// ---------- Build-time sanity checks ----------
// GPIO0-5 are the only pins that can wake the C3 from deep sleep.
static_assert(TOUCH_PIN >= 0 && TOUCH_PIN <= 5, "TOUCH_PIN must be GPIO0-5 to wake from deep sleep");
// The screen dims first and switches off later, so the off delay must be the longer one.
static_assert(DEFAULT_DIM_SEC < DEFAULT_DIM_SEC + SCREEN_OFF_SEC, "SCREEN_OFF_SEC must be positive");
static_assert(DIM_BRIGHTNESS < DEFAULT_BRIGHTNESS, "dimmed must be dimmer than normal");
static_assert(BATT_CRITICAL_MV > BATT_MISSING_MV, "a critical battery must still read as present");
