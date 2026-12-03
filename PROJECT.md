# ESP32-C3 Spotify "Now Playing" Bag Clip

A wearable clip that shows the song playing on your phone on a small OLED screen, with album art, what's playing next and a battery gauge. Tap once to play/pause, twice to skip, three times to go back. When nothing is playing it shows a little animated panda (blinks, waves, eats bamboo, dozes off), dims, and then sleeps (tap to wake). Runs on a rechargeable LiPo.

**Since v3 the clip talks to your phone over Bluetooth only.** No Wi-Fi, no phone hotspot, no Spotify developer keys. A small Android app, **My petPanda** (`phone-app-rn/`, React Native), sends the song to the clip and plays/pauses/skips when you tap the clip. The Wi-Fi code was removed on 1 Dec 2026 (it was never tested and v3 does not need it); the Wi-Fi-first v2 remains in git history.

Source of truth for the hardware: *Spotify Bag Clip Complete Guide v6* (in `docs/`). This file summarises it, tracks progress, and records where the firmware differs from the PDF.

## Status

| Stage | State |
|---|---|
| Project file + firmware v1 saved | Done (25 Nov 2026) |
| Firmware v2 (Bluetooth setup, battery, panda, album art, queue, settings, OTA) | Written 25 Nov 2026, superseded by v3 |
| Firmware v3: Bluetooth only + Android app | Written 25 Nov 2026, now **3.2.0** (`FW_VERSION` in `config.h`). Firmware and APK build on GitHub (see "Build check"). The board and the screen are proven; **the touch pad, the phone app and the battery have never run**. Reviewed 1 Dec 2026: see `docs/review-2026-12-01.md` |
| Animated idle panda + GIF converter (`tools/gif_to_frames.py`) | Written 25 Nov 2026. Compile checked on GitHub, **not yet seen on a real OLED** |
| Parts ordered | Main parts ordered 24–25 Nov 2026 and **arrived 29 Nov 2026** (see "Parts"). Second shop run 29 Nov: **1.3" SH1106 OLED** (pins VCC, GND, SCK, SDA; no header soldered), jumper wires (M-M, F-F), 5 × 1N5819-type diodes, 5 resistors (look like 100 kΩ, to measure), a buzzer that turned out **active** (one tone only), multimeter. The ₹251 soldering kit **arrived defective and was returned** (30 Nov). Third shop run **arrived 1 Dec 2026** (₹555): 830-point breadboard with power rails, 20 × M-F jumper wires, soldering iron, 50 g cored solder wire, flux paste. The ESP32 and OLED headers are still unsoldered, but the iron is now in hand. **Still to buy:** see "Still to buy" below |
| Pre-flight stage 1: USB & board | **Passed 29 Nov 2026** (Blink on GPIO 8, core 3.1.1). Notes: the first USB-C cable was charge-only; COM3–6 on the laptop are Bluetooth, the ESP32 is COM7; the factory firmware boot-looped, so the first upload needed BOOT held while plugging in, with Erase All Flash on |
| Pre-flight stage 2: OLED & touch | **Screen works** (3 Dec 2026: the ESP32-C3 header pins are soldered; the 1.3" SH1106 at 0x3C still runs on press-fitted wires, its own 4-pin header not soldered yet). Screen lights up and the firmware runs. **Touch works** (2 Dec 2026, TTP223 on GPIO 3 via breadboard, confirmed with `firmware/touch_test`), but the OLED dropped off the I2C bus during that rewiring, so screen and touch have not yet been seen working together — and hold-1.5 s opening the menu is still unchecked. See "Stage 2 touch: what was learned" below |
| Pre-flight stage 3: install app, pair, song shows on the clip | To do |
| Pre-flight stage 4: touch, dim & sleep | To do |
| Pre-flight stage 5: battery smoke test + battery level | To do |
| Firmware 3.3.0: the clip as a daily helper | Written 30 Nov 2026: hold meter (menu / ring my phone / SOS), reminders that wake the clip, habits and streak outfits, clock, steps, weather panda, breathing, flashcards, family notes, night light, busy mode, silent hours, "you forgot your bag", clip-to-clip hello, Bamboo stack. All three firmware builds and the APK compile on GitHub; every screen checked with `tools/preview`, **not yet tested on hardware or a phone** |
| Enclosure + final assembly | Panda case designed 29 Nov 2026, re-verified and fixed 1–2 Dec (`case/`: white front with black eye patches and nose glued on, black back with ears, paw sound grille). **Ordered 2 Dec 2026**, ₹300 incl. delivery, FDM **PETG**, front white, back black, 0.12–0.16 mm layers, no supports; a local shop prints it at their KPHB facility and delivers on the morning of 3 Dec. Assembly to do |
**Next step:** solder the 4-pin header onto the 1.3" OLED (it is still on press-fitted wires; use the breadboard as a jig — push the header strip into it pins-down, sit the board on top, solder from above). Then wire the TTP223 on the breadboard (VCC -> 3.3 V, GND -> G, I/O -> GPIO 3) and finish pre-flight stage 2 — one tap plays/pauses, hold 1.5 s opens the menu. Stages 3–4 follow with no further soldering: install the Android app on the Pixel, pair with the PIN, and check the song shows on the clip (and still shows after an hour with the phone locked). The ESP32-C3 header pins were soldered 3 Dec 2026.

## How the clip talks to your phone (Bluetooth only)

v2 needed Wi-Fi (usually your phone's hotspot) because the clip asked Spotify's servers for the song itself. A hotspot keeps the phone's Wi-Fi radio and mobile data busy all day, which drains the phone. v3 turns it around: **the phone already knows what's playing, so it tells the clip over Bluetooth Low Energy**, which uses a tiny fraction of the power.

```
 Spotify / YT Music / any player          Bag Clip app (Android)                 Clip (ESP32-C3)
 ───────────────────────────────          ──────────────────────                 ───────────────
 media session: title, artist,  ───────►  reads it (notification access) ──BLE──► OLED: song, art,
 position, cover, queue                   shrinks cover to 32×32 1-bit            progress, next up
                                ◄───────  play / pause / next / previous ◄──BLE── taps on the pad
```

| Job | How |
|---|---|
| Song title, artist, next up, progress, play/pause state | App → clip over BLE, on every change, plus a position re-sync every 30 s while playing (the clip counts along in between) |
| Album art | App shrinks the cover to a 32×32 black-and-white thumbnail (128 bytes) and sends it once per song |
| Play / pause / next / previous | Tap the clip → BLE notification → app presses the button on whatever is playing |
| Settings (brightness, dim, sleep, scroll speed, album art, silent hours, alerts, step goal, name) | App (or the phone page) → clip over BLE |
| Phone battery % | App → clip, shown on the info screen |
| The clock, for the panda's day and the reminders | App → clip with every update |
| Reminders, habits, flashcards, notes from the family | App → clip over BLE, kept in the clip's flash so they work with the phone away |
| Steps and the weather | App → clip every couple of minutes / half hour |
| Ring my phone, SOS, "you forgot your bag" | Clip → app over BLE: the phone plays its alarm even on silent, texts your contact where you are, or buzzes when the two part company |
| Pairing | Once, with the 6-digit PIN shown on the clip. Everything after that is encrypted |
| Firmware updates | USB cable |

What you gain: no hotspot, no Spotify developer app or keys, no Premium needed for the controls (they go through the Spotify app on your phone, so Free works with its usual skip limits), works with **any** music app, and both the phone and the clip use less battery.

What you give up: the phone needs the Bag Clip app, and it has to be within Bluetooth range (a few metres; fine in a bag).

**Battery on the clip.** The CPU runs at 80 MHz, and after pairing the clip asks for a slow connection (an exchange every 100–150 ms; the clip may skip up to 4 of them when idle). The OLED is now one of the bigger loads. Firmware 3.2.0 adds four more savings: (1) a minute after the panda dims, the **screen switches off** while staying connected, and a tap turns it straight back on (that tap does nothing else); (2) a picture is only sent to the screen when it changed; (3) after 15 s with nothing playing and no touch, the clip asks for an **even slower connection** (every 500 ms, may skip 2), and goes back to the fast one on a touch or when a song plays; (4) the radio sends at +3 dBm instead of +9, and the main loop dozes for 100 ms at a time while the screen is dim or off (a touch interrupt wakes it at once). **Note (1 Dec 2026 review):** the dim, screen-off and dozing behaviour only applied to the idle panda screen, so an unpaired clip sat on "Set me up!" at full brightness with a 200 Hz loop for 10 minutes. Now fixed: every static screen dims, switches off and dozes. The chip's automatic light sleep isn't available, because the Arduino ESP32 build has power management switched off. When nothing has played for the sleep time (default 5 min) the clip goes into deep sleep **even if the phone is connected**; tap it and the app reconnects by itself within a second or two. Real numbers still need measuring on the hardware.

### iPhone

**iPhone can't do this.** iOS doesn't let an app read what other apps (Spotify, Apple Music) are playing, and doesn't let it press their buttons, so there is no way to write the companion app for iPhone. (Apple's own protocol for this, AMS, works for Bluetooth accessories, but it's a different design; noted as a possible future step.) On an iPhone the only option is the Wi-Fi-first v2 firmware from git history, with your own Spotify keys.

## Files

```
esp32c3/
├── README.md                 ← quick start
├── PROJECT.md                ← this file
├── .gitignore                ← keeps build output out of git
├── .github/workflows/build.yml ← builds the firmware for both screens and the app on every push
├── docs/
│   ├── Spotify_Bag_Clip_Complete_Guide_v6.pdf
│   └── images/panda_idle.gif, panda_idle_preview.gif, panda_poses.png
├── firmware/bag_clip/        ← the firmware (one Arduino sketch, several tabs)
│   ├── bag_clip.ino          ← setup/loop, touch, sleep, sending taps to the phone
│   ├── menu.cpp/.h           ← the hold-to-open menu and its items
│   ├── dino.cpp/.h           ← Panda run (the jumping game)
│   ├── pet.cpp/.h            ← petting, moods and the daily feeding streak
│   ├── sound.cpp/.h          ← the piezo: clicks, tunes, Ring my clip
│   ├── motivation.h          ← the Motivation lines (edit freely)
│   ├── greeting_img.h, mood_img.h, music_img.h  ← generated images (see tools/)
│   ├── config.h              ← pins, timings, defaults, OLED_TYPE switch  (edit for hardware changes)
│   ├── ble_link.cpp/.h       ← Bluetooth service: song in, taps out, settings, status, lists
│   ├── ui.cpp/.h             ← every screen, icons, scrolling
│   ├── menu.cpp/.h           ← the menu and its pages (Games, My panda, My day, Settings)
│   ├── reminders.cpp/.h      ← water / medicine / class / stretch / bedtime, and waking up for them
│   ├── habits.cpp/.h         ← daily ticks and streaks (the panda's outfits come from these)
│   ├── cards.cpp/.h          ← flashcards sent from the app
│   ├── notes.cpp/.h          ← notes and hearts from the family
│   ├── steps.cpp/.h          ← steps from the phone, or from an MPU6050 on the clip
│   ├── peers.cpp/.h          ← clip-to-clip hello
│   ├── pet.cpp/.h            ← the panda's clock, moods, feeding and outfits
│   ├── sound.cpp/.h          ← the piezo buzzer: tunes, alerts and silent hours
│   ├── dino.cpp/.h           ← Panda run
│   ├── stack.cpp/.h          ← Bamboo stack (the second game)
│   ├── panda_anim.h          ← idle-screen animation frames, generated (swap for your own GIF)
│   ├── battery.cpp/.h        ← battery voltage and %
│   ├── settings.cpp/.h       ← settings stored in flash
│   ├── state.cpp/.h          ← shared state between tasks
├── phone-app-rn/             ← My petPanda, the Android app (React Native + a Kotlin engine)
│   └── app/src/main/java/com/bagclip/app/
│       ├── MainActivity.kt   ← setup steps, status, and everything you fill in for the clip
│       ├── MediaListener.kt  ← reads what's playing, handles taps and events from the clip
│       ├── ClipLink.kt       ← Bluetooth connection to the clip
│       ├── ClipData.kt       ← reminders, habits, flashcards, people, SOS contact, town
│       ├── Alerts.kt         ← find my phone, SOS text, "you forgot your bag"
│       ├── Weather.kt        ← the weather for your town (Open-Meteo, no account)
│       ├── Steps.kt          ← today's steps from the phone's own counter
│       └── ArtDither.kt      ← cover → 32×32 black-and-white thumbnail
├── case/                     ← panda case to 3D print: panda_case.scad (OpenSCAD), stl/ (ready to upload), README.md
└── tools/
    ├── gif_to_frames.py      ← turn any GIF into panda_anim.h (the idle animation)
    ├── png_to_bitmap.py      ← turn a still picture into an OLED bitmap
    ├── draw_panda.py         ← draws the default animated panda (docs/images/panda_idle.gif)
    └── preview/              ← draw every screen on a PC (no hardware): ./build.sh, see its README
```

The two v1 sketches (`spotify_bag_clip_wifi`, `spotify_bag_clip_ble`) and the Wi-Fi-first v2 are in git history.

## Parts

### Ordered (24–25 Nov 2026, arrived 29 Nov 2026)

| Part | What was ordered | ₹ | Check when it arrives |
|---|---|---|---|
| ESP32-C3 SuperMini | ESP32-C3 Super Mini Development Board, HW-466AB | 248 | The pin headers come loose: solder them on (short side into the board) before the jumper-wire bench test |
| 0.96" OLED | OLED Display 0.96 inch I2C / 4 pin, blue, SSD1306 | 144 | 4-pin I2C. Wire by the pin labels printed on *your* board (GND/VCC order varies). Shows everything in blue |
| TTP223 touch sensor | Red TTP223 1-channel capacitive touch sensor module | 9 | Leave the **A** and **B** solder pads open (the default). Bridging them changes the output mode and breaks tap detection and wake-from-sleep |
| TP4056 charger | TP4056 battery charging protection module (Type-C) | 18 | Must have **6 pads** (B+, B−, OUT+, OUT− plus USB). A 4-pad board has no battery protection: don't use it with the LiPo |
| LiPo battery | 3.7 V 450 mAh Li-Po, 602040 | 177 | 602040 = about 6 × 20 × 40 mm: 10 mm longer than planned and longer than the OLED board (~27 mm), so the case gets a little longer or the cell sits under the ESP32. Runtime about the same as 500 mAh |
| Slide switch | SPDT miniature slide switch | 6 | 3 pins |
| Heat-shrink | Heat shrink sleeve tube, 4 mm, black, 1 m | 15 | |
| ~~Soldering kit~~ | ~~Walkers Beginners 10-in-1 mobile soldering kit~~ | ~~251~~ | **Arrived defective, returned 30 Nov 2026 and refunded.** A replacement is in "Still to buy" below |

Ordered so far: **₹868**, less the ₹251 refund for the soldering kit = **₹617** kept.

### Third shop run (arrived 1 Dec 2026)

| Part | What arrived | ₹ | Notes |
|---|---|---|---|
| Breadboard | 830-point, power rails on both long edges | 65 | Replaces the 400-point in the old list. Use the + / − rails for 3.3 V and GND |
| M-F jumper wires | 20 × male-to-female | 30 | Female end onto the OLED / TTP223 header pins, male end into the breadboard |
| Soldering iron | Plain yellow pencil iron, **no stand supplied** (the shop had none) | 140 | Tin the tip the first time it heats, or it oxidises and stops taking solder. Stand: an empty steel tin on a ceramic tile, and a switched extension board so it can be turned off between joints |
| Solder wire | DL Platinum, 50 g, **cored** (rosin inside) | 290 | About 15 × more than this build needs. Being cored, the flux paste below is a spare |
| Flux paste | Red tin, "Soldering Paste" | 30 | **Do not use on the boards** — see Safety rule 5 |

This run: **₹555**. Still no passive buzzer and no iron stand: the shop had neither.

### Optional extras

| Part | Price (India, approx.) | What it adds |
|---|---|---|
| MPU6050 / GY-521 motion sensor | ₹120–180 | The clip counts its own steps instead of using the phone's (`STEP_SENSOR 1` in `config.h`). Wires to the same two I²C pins as the screen — see "Step counter on the clip" |
| A second Bag Clip | — | Clip-to-clip hello: two clips that pass each other wave and say hello by name |

### Still to buy

Updated 1 Dec 2026, after the third shop run. The diode, resistors, 1.3" OLED and
multimeter came on 29 Nov; the breadboard, M-F jumpers, iron, solder and flux on 1 Dec.
Nothing left here blocks pre-flight stages 2–5 — the rest is assembly and sound.

| Part | Search for | Qty | Why | ₹ |
|---|---|---|---|---|
| Soldering iron stand | "soldering iron stand" | 1 | The 1 Dec iron came without one and the shop had none. Until then: an empty steel tin laid on a ceramic tile, never wood or plastic | 30–60 |
| **Passive piezo buzzer** | "12mm piezo disc" or "passive piezo buzzer" (**not** "active buzzer") | 1 | The buzzer bought on 29 Nov turned out active: one fixed tone, so none of the 23 tunes in `sound.h` can play. Add one 100 Ω resistor (GPIO 10) | 10–20 |
| **Keyring / split ring** | "split key ring 25mm", nylon if you can find one | 1 | Replaces the badge clip: the Path A case restyle (30 Nov) prints the loop into the front part. Nylon preferred — a steel ring sits close to the ESP32-C3 antenna | 10–20 |
| Double-sided foam tape | "double sided foam tape" | 1 | Holds the sandwich stack together (Step C) | 20–50 |
| Kapton or electrical tape | "kapton tape" / "electrical insulation tape" | 1 | Wraps the LiPo. The 1 Dec iron came on its own, with no tape | 20–60 |
| 100 nF capacitor (optional) | "104 ceramic capacitor" | 1 | Steadier battery reading | 2 |
| **Case print** (1.3" files) | upload the STLs to a 3D printing service | 1 set | PETG, 0.2 mm layers, 4 walls, no supports. iamRapid quoted ₹366 for the old two-colour pair; the Path A restyle is one colour, so it should come in under that. **Do not order yet — the keychain restyle is still on paper** | ~300 |

Rough total: **₹400–550** including the case print.

Dropped from this list because the Path A keychain replaces it: metal alligator badge clip with strap.

Stages 1–4 of the pre-flight checklist need only the board, OLED, touch sensor, breadboard and jumper wires — plus the headers soldered onto the ESP32-C3 and the OLED, so they sit on the breadboard. No battery soldering until stage 5. Step-by-step 3D build guide (bench test, soldered wiring, assembly, soldering basics): https://claude.ai/artifact/6hmrLLUdS83oHmUgmjvU4m (private to the repo owner unless shared). The diode and resistors aren't needed until stage 5.

## Safety rules (read before wiring)

0. **Set the TP4056's charge current BEFORE the cell is ever connected.** Stock 6-pad
   modules ship with R3 = 1.2 kΩ ("122"), which sets **1000 mA** — that is 2.2C into a
   450 mAh cell, and it means heat, swelling and a fire risk. Replace R3 with **4.7 kΩ**
   ("472", ~270 mA) or 3 kΩ ("302", ~400 mA). If you can't do that SMD rework, buy a module
   that is already set for a small cell. Then: solder the cell's leads **last**, one at a
   time, cut to different lengths; meter the bare leads first (red−black should read
   3.6–4.0 V) because reversing them into B+/B− destroys the protection chip and heats the
   cell; and check B+→B− and OUT+→OUT− for shorts before the cell goes on. Charge with the
   switch **OFF**, never in a bag or pocket, never a puffed cell, 0–45 °C only, and watch
   the first charge with the case open.
1. **Battery goes to the 5V pin only.** TP4056 OUT+ (through the switch and the diode) → ESP32-C3 **5V**. Never 3.3V: a full LiPo is 4.2 V and will damage the 3.3 V rail.
2. **Never wire the battery straight to GPIO4.** It must go through the two resistors; 4.2 V on a GPIO pin will damage the chip.
3. **Check the OLED pin labels.** Some print GND, VCC, SCL, SDA and others VCC, GND, SCL, SDA. Wire by the text on *your* board.
4. **Fit the diode (Step B).** It stops USB on the ESP32 from feeding back into the LiPo. Without it, the switch must be OFF before plugging USB-C into the ESP32-C3. Check the stripe direction before soldering: stripe towards the ESP32.
5. **Never put the red "Soldering Paste" on the boards.** Those tins are usually acid-based (zinc chloride), sold for plumbing and sheet metal. On electronics the acid keeps working after the joint cools and eats copper tracks over the following months. The 50 g solder wire is **cored**, so the rosin it needs is already inside. Keep the tin for household metal work.

## Wiring

### Step A: bench test with jumper wires (USB powered, no solder)

| ESP32-C3 | OLED | TTP223 | Purpose |
|---|---|---|---|
| 3.3V | VCC | VCC | Power (share via breadboard / Y-splice) |
| GND | GND | GND | Common ground |
| GPIO 8 | SDA | — | I2C data |
| GPIO 9 | SCL | — | I2C clock |
| GPIO 3 | — | I/O (SIG) | Touch input + deep-sleep wake (must be GPIO 0–5) |

**Piezo buzzer (optional, for sound):** GPIO 10 → 100 Ω resistor → piezo (+, red) → piezo (−, black) → GND. It must be a **passive** piezo (a bare piezo disc, or a "passive buzzer"). An active buzzer only ever makes one tone. Without the 100 Ω it still works, just with no protection for the pin. In the 1.3" case the buzzer stands upright on the inside of the **front** wall, in the bottom-left corner behind a small paw-shaped sound grille, with its rim dropped into a round seat; it takes a standard **active can, 12 mm across and up to 10 mm tall** (the one already owned), or a flat disc. Glue it round the rim only, never across the face. The 0.96" case is too narrow for a can and takes a flat disc on the side wall between three nubs.

For this bench test leave `BATT_FITTED 0` in `config.h` (the default): with no battery resistors fitted the clip hides the battery icon instead of reading the empty pin as a flat battery.

### Step B: battery and charging (10 solder joints)

| From | To | Notes |
|---|---|---|
| LiPo red (+) | TP4056 B+ | |
| LiPo black (−) | TP4056 B− | |
| TP4056 OUT+ | Switch centre pin | |
| Switch outer pin | Diode **anode** (the end *without* the stripe) | |
| Diode **cathode** (the end *with* the stripe) | ESP32-C3 **5V** | Feeds the onboard 3.3 V regulator |
| TP4056 OUT− | ESP32-C3 GND | |

```
 LiPo ── TP4056 ── OUT+ ── switch ──┬──►|── ESP32-C3 5V pin ── (USB-C on the ESP32 also lands here)
                                    │  1N5819
                                    └── battery divider (Step B2)
```

**Why the diode:** the ESP32's 5V pin is wired straight to its USB-C socket. Without the diode, plugging a cable into the ESP32 while the switch is on pushes USB's 5 V backwards into the TP4056 output and the LiPo. The Schottky diode only lets current flow from the battery to the board, never back, so it's safe to plug USB into either socket with the switch in any position. Put heat-shrink over it.

The price is ~0.3 V lost across the diode, so the board sees about 3.4 V from a half-empty battery instead of 3.7 V. That's still enough for the regulator; the clip now stops at 3.5 V battery instead of 3.45 V.

### Step B2: battery level (2 resistors, 4 solder joints)

A voltage divider halves the battery voltage (max 4.2 V → 2.1 V) so the ESP32-C3's ADC can read it. It goes on the **battery side of the diode** (the switch's outer pin), so it measures the real battery voltage, not the diode's output or USB.

```
 Switch outer pin (= battery + when switched on; same pad as the diode's anode)
        │
      [R1 100 kΩ]
        │
        ├──────────── GPIO 4   (REQUIRED: 100 nF capacitor from GPIO 4 to GND)
        │
      [R2 100 kΩ]
        │
       GND
```

| From | To |
|---|---|
| Switch outer pin (same pad as the diode's anode) | R1, one leg |
| R1, other leg | **GPIO 4** and R2, one leg |
| R2, other leg | ESP32-C3 **GND** |

- Taking it after the switch means the divider draws nothing when the clip is switched off. While on, it draws ~20 µA, which is small next to the clip itself.
- Switch off and USB in the ESP32: the divider has no power, so the clip simply hides the battery icon. Switch on and USB in: the board runs from USB (the diode blocks the battery) and the icon shows the battery's charge.
- **Switch the reading on:** set `BATT_FITTED 1` in `config.h` and flash again. Until then the clip ignores GPIO 4 (no battery icon, no low-battery shutdown).
- **Calibrate once:** hold the touch pad for 1.5 s to open the menu and choose Info, compare "Batt x.xx V" with a multimeter on the battery, and set `BATT_CAL` in `config.h` to *real ÷ shown* (e.g. 4.02 / 3.95 = 1.018).
- Below ~3.5 V (battery) the board's regulator starts to brown out after the diode drop, so the clip shows "Battery low / Charge or switch off" and sleeps. **Switch it off** (or charge it): even asleep the board keeps drawing a little, and a flat LiPo left on keeps draining.
- Using different resistors: set `BATT_DIVIDER` in `config.h` to (R1 + R2) ÷ R2. Keep the pin voltage under 2.5 V.

### Step B3: remove the power LED (recommended)

The SuperMini's red power LED is on whenever the board has power, **including deep sleep**, and draws about 1 mA. That's more than the rest of the sleeping clip and empties the 450 mAh battery in about two weeks of "sleep". Remove it: hold the iron on the LED (or its tiny resistor next to it) for a second and flick it off, or cut its resistor with a craft knife. The blue LED on GPIO 8 is separate and only flickers with OLED traffic. After this, measure the current with a multimeter in series with the switch: asleep it should be well under 1 mA. For storage, always slide the switch off.

### Step C: sandwich stack

1. Front: OLED facing out.
2. Middle: LiPo wrapped in Kapton/electrical tape, foam-taped to the OLED's back.
3. Back: ESP32-C3 + TP4056 on short 3–4 cm wires, resistors heat-shrunk along the wires. Keep the ESP32 antenna tip away from metal.
4. TTP223 glued flat against the inside wall of the case (senses through 2–3 mm plastic). Clip or N52 magnets epoxied to the rear.

**With the panda case (`case/`):** the charger and ESP32 stick to the inside of the black back instead, USB-C sockets down in the two openings, so their wires need to be 6–8 cm long. Full steps and ordering in `case/README.md`.

## Software setup

### Firmware

**Arduino IDE** (Tools menu):
- Board: **ESP32C3 Dev Module** (ESP32 core **3.x**)
- USB CDC On Boot: **Enabled**
- Partition Scheme: **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)**

**Libraries** (Library Manager):

| Library | Version | Needed for |
|---|---|---|
| Adafruit SSD1306 + Adafruit GFX Library | latest | always |
| Adafruit SH110X | latest | for the 1.3" OLED, which is the default (`OLED_TYPE OLED_SH1106` in `config.h`) |
| NimBLE-Arduino (h2zero) | **2.x** | always |

The firmware needs **no `secrets.h`**, no Spotify keys and no passwords. Just open `firmware/bag_clip/bag_clip.ino` and upload.

### Phone app (Android 8 or newer)

Your phone: **Google Pixel** (stock Android 13+). No background-killer settings needed; do the *Allow restricted settings* step below.

1. **Get the APK.** On GitHub open **Actions → Build firmware and app**, click the latest green run, and download **my-petpanda-app** at the bottom (a zip with `app-release.apk` inside). On the phone: sign in to GitHub in Chrome first (artifact downloads need it), then **Files → Downloads → tap the zip → Extract**. Each build is kept for 90 days. Or build it yourself: see `phone-app-rn/README.md`.
2. **Install it.** Copy the APK to the phone and open it. Android asks to allow installing from that app (Files / Chrome): allow it. Play Protect may warn that it's an unknown app; choose *Install anyway*. **Updating later:** every build is signed with the same key (`phone-app-rn/bagclip-debug.keystore`), so a newer APK installs straight over the old one and keeps all the permissions below. No uninstall needed.
3. **Open Bag Clip** and do the three steps on its screen:
   1. **Allow Bluetooth** (Android asks for "Nearby devices").
   2. **Allow reading what's playing**: switch on *Bag Clip* in the *Notification access* list. Android calls it that because media info comes through the same door; the app ignores your notifications' content. **Android 13+:** for apps installed from a file this switch is greyed out at first. Go to *Settings → Apps → Bag Clip → ⋮ (top right) → Allow restricted settings*, then switch it on.
   3. **Find my clip**: tap the clip to wake it, tap the button, and type the **6-digit PIN** the clip shows when your phone asks. (Android 8–11: switch **Location** on in quick settings while searching; those versions only find Bluetooth devices with Location on.)
4. Optional but recommended: **Let it run in the background** → set Bag Clip to *Unrestricted*. Xiaomi/Redmi/POCO, Oppo/Realme, Vivo and some Samsung phones kill background apps aggressively; on Xiaomi also enable *Autostart*.
5. Play a song in any app. Title, artist, album art and progress appear on the clip within a second or so.
6. Scroll down the app's screen for everything else the clip can show, each with its own **Save
   to clip** button: **My day** (reminders), **Habits**, **Flashcards**, **Notes from the
   family**, **Weather panda** (your town), **Steps**, **SOS** (who to text) and **Clip
   settings** (silent hours, the forgotten-bag alert, clip-to-clip hello, busy mode, step goal,
   the clip's name).

**The permissions it asks for, and when.** Bluetooth and notification access are the two it
needs to work at all (steps 1 and 2). The rest are asked for only when you switch that feature
on, and the app works without them: *notifications* (so the alerts can show), *physical
activity* (steps), *send SMS* and *location* (SOS — the location is read only when an SOS goes
out, and only the last position the phone already knew; without SMS permission the app opens a
ready-made message for you to send yourself) and *internet* (the weather, and only once you
have typed a town).

**Before the hardware arrives (one-hour test):** do steps 1–3.2 (skip *Find my clip*), play a song, check the app's screen shows it, lock the phone for an hour, then open the app again: it should still show the right song. That proves the phone half works.

The app keeps running in the background on its own (Android keeps apps with notification access alive), reconnects whenever the clip wakes up, and follows whichever app is playing.

### Bluetooth protocol (for nRF Connect or your own app)

Service `b4c1a000-6f1a-4a8e-9c3e-2f5d7a0e1c00`. All characteristics need the PIN pairing first (plain "Just Works" pairing is refused), and a connection that hasn't paired within 45 s is dropped. Text is UTF-8.

| Characteristic | Direction | Format |
|---|---|---|
| `b4c1a002…` Settings | read / write | `brightness=200;dim=8;sleep=5;scroll=3;art=1;sound=2;quiet=1;qfrom=22;qto=7;leave=1;peers=0;sos=1;busy=0;goal=6000;name=BagClip` (any subset; sound 0 off, 1 low, 2 high; `quiet`/`qfrom`/`qto` silent hours; `leave` the forgotten-bag alert; `peers` clip-to-clip hello; `sos` the 5-second hold; `busy` do-not-disturb; `goal` steps a day; `name` up to 12 letters, digits, spaces, `-` or `_`, in use after the clip restarts) |
| `b4c1a003…` Control | phone → clip | `toggle`, `play`, `pause`, `next`, `prev`, `refresh` (the clip passes them on to the app); `ring` / `ringstop` (Ring my clip, handled on the clip); `nightlight`; `sosok` / `sosfail` (the app's answer to an SOS) |
| `b4c1a004…` Status | read / notify | `fw=`, `mode=`, `bat=`, `mv=`, `usb=`, `app=`, `playing=`, `title=` … lines |
| `b4c1a005…` Now playing | phone → clip | newline-separated `key=value`, any subset: `title`, `artist`, `next`, `dur` (ms, 0 = unknown length), `pos` (ms), `play` (1/0), `app`, `pbat` (%), `time` (the phone's local time in seconds since 1970, shifted into its time zone: the clip's clock), `steps` (today's count), or `clear=1` for nothing playing. Up to 512 bytes |
| `b4c1a006…` Album art | phone → clip | exactly 128 bytes: 32×32, 1 bit per pixel, rows top to bottom, MSB = leftmost, 1 = lit. An empty write (0 bytes) clears the art; longer writes are rejected |
| `b4c1a007…` Buttons | clip → phone (notify) | `toggle`, `next`, `prev`, `refresh` when the pad is tapped. Subscribing marks the app as linked |
| `b4c1a008…` Lists | phone → clip (read back) | First line `kind=…`, then its lines. `reminders`: `slot=on,kind,hour,minute,untilHour,everyMin,days,habit,label` (kind 0–5 = water, medicine, class, stretch, bedtime, other; days is a bit per weekday, bit 0 = Sunday, 127 = every day; habit = which habit a "done" ticks, −1 = none). `habits`: `slot=label` (an empty label clears it). `cards`: `question|answer` lines, `cards+` adds more. `note`: `from=`, `text=`, `heart=1`. `weather`: `cond=` (sun, cloud, rain, storm, snow, fog), `temp=`, `max=`, `tip=`. `steps`: `n=`. `get` + `what=reminders\|habits\|cards\|notes\|settings` puts that list in the characteristic to read back. Up to 512 bytes a write |
| `b4c1a009…` Events | clip → phone (notify) | `findphone` / `findphonestop` (ring the phone, even on silent), `sos` (text my contact where I am), `sleeping` (going to sleep on purpose, so the app doesn't call it a forgotten bag) |

### Settings

| Setting | Default | Range | What it does |
|---|---|---|---|
| Brightness | 200 | 1–255 | OLED contrast |
| Dim after | 8 s | 0–3600 (0 = never) | Dims the panda screen when nothing has happened for this long |
| Sleep after | 5 min | 0–240 (0 = never) | Deep sleep when nothing is playing, even while the phone is connected. Tap to wake; the app reconnects by itself |
| Scroll speed | 3 | 1–5 | Long titles scroll at 12 / 20 / 30 / 42 / 60 pixels per second |
| Album art | on | on/off | 32×32 black-and-white thumbnail |
| Sound | High | Off / Low / High | Piezo buzzer volume (`SOUND_DUTY_LOW`/`_HIGH` in `config.h`). Also menu → Settings → Sound |
| Silent hours | on, 22–7 | on/off + two hours | Between those hours alerts flash the screen instead of beeping (an SOS still beeps). Needs the phone's clock |
| Forgot bag | on | on/off | The clip beeps and shows "You forgot your bag!" when the phone walks off while the clip is awake |
| Clip hello | off | on/off | Say hello to a friend's clip nearby. The clip keeps advertising while this is on, so it costs a little battery |
| SOS | on | on/off | Whether holding the pad for 5 s starts an SOS |
| Busy mode | off | on/off | Headphones on: no reminders, no hellos |
| Step goal | 6000 | 0–60000 (0 = none) | The panda dances when you reach it |
| Clip name | BagClip | up to 12 characters | What your phone and other clips see. It changes when the clip next restarts |

Defaults live in `config.h`; changes from the app, the phone page or the web page are saved in flash.
Reminders, habits, flashcards and notes are kept in flash too, and are edited in the app.

### Your day on the clip (reminders, habits, flashcards, notes)

All of these are typed in the **Bag Clip app** and kept in the clip's flash, so they work with
the phone in your bag or switched off.

- **Reminders** (8 slots). Each is a time, optionally "then every N minutes until hour H", the
  days it runs on, and the habit it ticks off when you tap "done". The clip sets a wake-up
  timer for the next one before it sleeps (`reminderNextDelaySec()`), wakes, shows it, and
  goes back to sleep if you don't touch it — so a water or medicine reminder arrives even
  though the clip spends the day asleep. It starts with Water (every 2 h, 9:00–21:00),
  Stretch (hourly, 10:00–19:00), Bedtime (22:00), and Medicine and Class switched off.
  Reminders in the app are matched to a picture by their name (anything with "water" gets the
  drop, "med"/"pill" the tablet, "class"/"study"/"read" the book, "stretch"/"walk" the figure,
  "bed"/"sleep" the moon), and to a habit with the same name.
- **Habits** (6 slots). A tick a day each, with a streak. The longest streak — habits or
  feeding the panda — decides the panda's outfit.
- **Flashcards** (20). One line per card in the app, `question | answer`, about 40 letters a
  side. They go to the clip in pieces because one Bluetooth write holds about 500 characters.
- **Notes** (last 5). Whoever has the phone picks their name in the app, types a line and
  sends it; the clip shows it straight away with hearts and keeps it to read again.

### Steps, and the weather

Steps normally come from the phone's own step counter (the app needs Android's "physical
activity" permission) and are sent to the clip every couple of minutes. The panda dances the
first time you reach the day's goal.

The weather comes from [Open-Meteo](https://open-meteo.com) — free, no account. Type your town
in the app; it looks the town up once, then fetches the weather every half hour and sends the
clip a word (`sun`, `cloud`, `rain`, `storm`, `snow`, `fog`), the temperature, today's high and
a one-line tip. **Nothing is sent anywhere until you fill in a town**, and all that leaves the
phone is the town name you typed.

### Step counter on the clip (optional, about ₹150)

The clip can count its own steps instead of using the phone's, which also means the step screen
works with the phone away. Fit an **MPU6050** breakout (GY-521, ₹120–180):

| MPU6050 | ESP32-C3 |
|---|---|
| VCC | 3.3 V |
| GND | GND |
| SDA | GPIO 8 (the same wire as the OLED) |
| SCL | GPIO 9 (the same wire as the OLED) |

It shares the I²C bus with the screen, so it needs no extra pins. Then set `STEP_SENSOR 1` in
`config.h` and flash again. The clip counts a step when the shake rises past `STEP_THRESHOLD`
(1.18 g) having been below it, at most four a second — close enough for a clip hanging off a
bag. With no sensor fitted (or `STEP_SENSOR 0`) the phone's count is used.

### Checking the screens without the hardware

`tools/preview/` builds the clip's real drawing code (`ui.cpp` plus Adafruit-GFX) for a PC and
draws every screen into a PNG, so a layout can be checked before flashing anything:

```bash
cd tools/preview && ./build.sh && ./preview | python3 to_png.py out/
```

`out/contact-sheet.png` puts them all on one page (a copy is in
`docs/images/screens_preview.png`). Everything the screens ask about (battery,
clock, reminders, habits…) is faked in `preview.cpp` — change the numbers there to see other
cases. It needs Adafruit-GFX installed (or `GFX_DIR=...`) and Python with Pillow.

### The idle panda animation

When nothing is playing, the left half of the screen shows a 64×64 panda that loops through a ~35 s routine: looks around and blinks, waves, yawns (paw over its mouth), stretches, hops, winks, hums, sneezes, gets dizzy, gets heart eyes, then dozes off with floating z's. The text on the right ("Nothing playing", "Paused", ...) stays as before.

![panda animation, 4x size](docs/images/panda_idle_preview.gif)

![the 23 pictures](docs/images/panda_poses.png)

How it runs on the clip:

- **Pictures in flash, not RAM.** `firmware/bag_clip/panda_anim.h` holds each different picture once (23 × 512 bytes = 11.8 KB of flash) plus a play list of (picture, milliseconds). Repeats like "blink, open, blink" reuse the same picture. RAM use is 2 variables.
- **Non-blocking.** No `delay()`: each pass of `loop()` checks whether the current step's time is up. The screen is only redrawn when the picture actually changes (at most ~5 times a second, during the wave) or once a second for the battery/status text, so Bluetooth and the touch pad are as responsive as before and the I²C bus is idle most of the time.
- **Dims and stops.** After the *Dim after* time (default 8 s) the screen dims and the animation freezes on the dozing "zzz" picture, redrawing only every 5 s. Any tap or new song wakes it up and the routine starts again. `SCREEN_OFF_SEC` (60 s, config.h) after dimming, the screen switches off; the first tap only turns it back on. Deep sleep after the *Sleep after* time is unchanged.

### Your own animation

Any animated GIF works (`pip install pillow` first):

```
python3 tools/gif_to_frames.py my.gif --preview check.gif
```

That overwrites `firmware/bag_clip/panda_anim.h`; flash the sketch again and it plays. Open `check.gif` first to see exactly what the OLED will show (4× size). The script:

- shrinks the GIF to fit 64×64 (keeps its shape, centred on black) and keeps each frame's own timing;
- lights up the **bright** parts. For a dark drawing on a white background add `--invert`; for photos or shaded art add `--dither`; if it looks too thin or too blobby, try `--threshold 80` or `--threshold 160`;
- keeps at most 24 different pictures (`--max-frames`, 512 bytes each) so a long GIF doesn't fill the flash; it picks them evenly and stretches their timing;
- `--speed 0.5` plays it at half speed, `--rest N` picks the step that's frozen on screen while dimmed (default the first; the default panda uses `--rest 64`, the zzz picture).

Simple, high-contrast GIFs with a plain background look best: on a 1-bit 64×64 screen, cartoon outlines read well and detailed photos turn to noise. To change the default panda itself, edit `tools/draw_panda.py`, then run it and the converter:

```
python3 tools/draw_panda.py
python3 tools/gif_to_frames.py docs/images/panda_idle.gif --rest 64
```

## Editing the greeting

At switch-on the clip shows a birthday greeting before anything else, one tap per step:

1. The panda wearing its cap, **"Happy birthday Kusuma."**
2. Tap: the panda's paw reaches up, takes the cap off and lifts it away (about 1.2 s).
3. The panda without its cap, **"From your lovely panda"**.
4. Tap: the normal screens.

![greeting animation](docs/images/greeting_anim_preview.gif)

Everything about it is drawn by one script, `tools/make_oled_panda.py`, which writes `firmware/bag_clip/greeting_img.h`. Don't edit the `.h` by hand; change the script and run it again:

| To change | Edit, in `tools/make_oled_panda.py` |
|---|---|
| The words | `SCREEN_1_LINES`, `SCREEN_2_LINES` at the top (1–4 short lines each; the font shrinks to fit) |
| How the paw moves, how fast | `ANIMATION` at the top: each step says where the paw ends, where the cap ends, how many pictures and how many milliseconds each |
| The drawing | `panda()`, `hat()`, `paw()` |

```
python3 tools/make_oled_panda.py
```

Then look at `docs/images/greeting_1_preview.png`, `greeting_2_preview.png` and `greeting_anim_preview.gif` (enlarged OLED look) and flash `firmware/bag_clip` again.

- **Switch it off** without deleting anything: `GREETING_ENABLED 0` in `firmware/bag_clip/config.h`.
- While the greeting is showing, taps only move it on (nothing is sent to the phone). If the clip goes to sleep in the middle, a tap wakes it on the same step; it starts from the top only after switching off and on.
- The firmware side is small: `uiGreeting()` and `uiGreetingHatOff()` in `ui.cpp`, and the `greetStage` lines in `bag_clip.ino`.

## Screens

| Screen | When |
|---|---|
| Now playing | Status bar (play/pause icon, Bluetooth icon with an x when the phone isn't connected, battery %), album art on the left, title / artist / ► next-up scrolling on the right, elapsed and total time, progress bar |
| Paused | Same as now playing with a pause icon for 10 s, then the panda |
| Panda (idle) | Animated panda with "Nothing playing", "Paused", "Phone not connected" or "Open the Bag Clip app". Dims after the dim time, sleeps after the sleep time |
| Greeting | At switch-on: panda in its cap with "Happy birthday Kusuma.", tap, the panda's paw takes the cap off, then "From your lovely panda", tap, then the normal screens. Survives sleep; starts over only after switching off and on. See "Editing the greeting" |
| Set me up! | Never paired: open the app and tap Find my clip |
| Bluetooth PIN | While your phone pairs |
| Hold meter | Hold the pad on a normal screen and a meter appears saying what letting go will do: **1.5 s the menu**, **3 s ring my phone**, **5 s SOS**. Times in `config.h` (`HOLD_MENU_MS`, `HOLD_PHONE_MS`, `HOLD_SOS_MS`) |
| Menu | Let go of the hold meter at "Menu". Tap moves to the next item, hold chooses it; inside an item, hold goes back. Closes by itself after 30 s untouched. Pages: Music player, **Games** (Panda run, Bamboo stack), **My panda** (Feed panda, Outfits, Motivation, Busy mode, Show greeting), **My day** (Reminders, Habits, Clock, Steps, Weather, Breathe, Flashcards, Notes, Night light, Find my phone), **Settings** (Brightness, Sound, Silent hours, Forgot bag, Clip hello, Step goal), Info, Power off, Exit |
| Music player | Menu: the song and artist, the panda with headphones (nods along, eyes closed, while a song plays), a record that spins while playing, big previous / play-pause / next buttons and a progress line; 1 tap play/pause, 2 taps next, 3 taps previous (the music plays on the phone). Panda: `tools/make_music_panda.py` writes `music_img.h`; layout numbers at the top of `uiMusic()` in `ui.cpp` |
| Panda run | Menu: tap to make the panda jump over the bamboo (one stalk or a pair); it speeds up as you go. Jump into the floating bamboo leaves for +10 (the panda munches them). Day (sun, clouds) and night (moon, twinkling stars) swap every 300 points. Game over: the panda sits down and eats a bamboo stalk; with a new high score it dances instead and the box says NEW BEST!. The high score is kept until the clip is switched off. Pictures: `RUNNER_ROWS`, `SIT_BODY`, `DANCE_BODY`, `drawBamboo()`, `drawLeaf()`, `drawSky()` in `ui.cpp`; speeds and leaf spacing in `dino.cpp`; points per leaf and day/night length in `dino.h` |
| Feed panda | Menu: the panda munches bamboo, then says thanks and shows how many days in a row it has been fed; fed already today: "I'm full!". Not fed by `HUNGRY_FROM_HOUR` (9:00): the idle panda looks sad with a tear and says "I'm hungry". Kept in flash (`pet.cpp`) |
| Pet the panda | One tap on the idle panda: it giggles ("Hehe!", ^^ eyes, blush) with hearts floating up. If a song is paused, the tap also starts it again. (Starting music when nothing is loaded: menu → Music player → tap) |
| Panda's day | Needs the phone's time (the app sends it with every update; the clip keeps it through sleep). Morning 6–10: yawns now and then, "Good morning!". Lunch 12–14: munches bamboo, "Lunch time!". Night 22–6: sleeps in a sleep cap with z's, "Good night". Hours in `config.h`; pictures from `tools/make_panda_moods.py` (`mood_img.h`). The Info screen shows the time |
| Panda's outfits | The idle panda wears one of three hats (a bamboo sprout, a cowboy hat, a party hat) depending on the time of day, the season and the week. Five slots a day (6, 9, 12, 14 and 18 o'clock; the sleep cap at night), and the season follows the month (spring Mar–May, summer Jun–Aug, autumn Sep–Nov, winter Dec–Feb; `SOUTHERN_HEMISPHERE 1` flips them). Every other week the slots swap to a second set of hats, so it doesn't repeat. No hat until the phone has sent the time, and none while it naps (the z's sit there). The which-hat table is `HATS` in `pet.cpp`; slot hours and the hemisphere are in `config.h`; drawings from `tools/make_panda_outfits.py` (`outfit_img.h`, `outfit_ids.h`; preview `docs/images/panda_outfits_preview.png`) |
| Dancing panda | Now Playing: the panda in headphones dances (sways and bobs) where the album cover goes; with a cover it takes over for 5 s every 15 s (`DANCE_EVERY_S`, `DANCE_FOR_S` in `config.h`) |
| Motivation | Menu: one line at a time, tap for the next. Edit the lines in `firmware/bag_clip/motivation.h` |
| Brightness | Menu: tap through Low / Medium / High, hold to save |
| Sound | Menu: tap through Off / Low / High (each plays a sample), hold to save. Piezo buzzer on GPIO 10 (`sound.cpp`, the tunes are at the top). Sounds: a click per tap (one for play/pause, two rising for next, two falling for previous; `SOUND_TAP_CLICKS 0` turns them off), menu open/choose/back blips, Happy Birthday with the greeting, a pop when the cap comes off, Panda run (jump, leaf, a ding every 100 points, game over, NEW BEST fanfare), nom nom when fed or "uh-uh" when full, a giggle when petted, a sad chirp when hungry (at most hourly), a warning at 15 % battery and before "Battery low" sleep, a goodbye at Power off |
| Ring my clip | App → "Ring my clip": the clip shows "Here I am!" and plays a loud ring for 20 s (even with Sound off) until the pad is tapped. Only while the clip is awake and connected: asleep, Bluetooth is off |
| Reminder | Water, medicine, class, stretch or bedtime, with its own little picture. The clip **wakes itself from sleep** in time for one. A tap says "done" (and ticks off the habit it is tied to), otherwise it goes after 30 s. Edit them in the app; `reminders.cpp` |
| Reminders | Menu → My day: today's list with the times, a tick on the ones already done. Tap moves, two taps tick one off |
| Habits | Menu → My day: your daily ticks with the streak of each. Tap moves, two taps tick. The streaks earn the panda's outfits; `habits.cpp` |
| Outfits | Menu → My panda: what the panda is wearing and what comes next. Bow tie at 3 days in a row, cap at 7, scarf at 14, crown at 30 (the best of the feeding streak and the habit streaks). Drawn in code over the panda: `drawOutfit()` in `ui.cpp` |
| Clock | Menu → My day: the time big, the seconds creeping along, the day and date. Needs the phone's clock |
| Steps | Menu → My day: today's steps and the goal, with a bar. The panda dances the moment you reach the goal (and on the Steps screen after). The count comes from the phone, or from a motion sensor on the clip (`STEP_SENSOR`) |
| Weather panda | Menu → My day, and on the idle screen: sunglasses when it's sunny, an umbrella when it's wet, the temperature and a one-line tip. The app sends it; type your town in the app |
| Breathe | Menu → My day: the panda's belly grows and shrinks — in for 4 s, hold 2 s, out for 6 s (`BREATHE_*_MS` in `config.h`) — and counts the rounds |
| Flashcards | Menu → My day: a tap shows the answer, another picks a new card. Up to 20 cards, typed in the app |
| Notes | A note from the family pops up with hearts floating, and the last five stay in menu → My day → Notes. Sent from the app by whoever is holding the phone |
| Clip-to-clip hello | Two clips that pass each other wave and say hello by name (menu → Settings → Clip hello; off by default because the clip has to keep advertising) |
| Night light | Three taps on the idle panda, or menu → My day: the whole screen goes white for two minutes, tap to stop (a white OLED draws about 30 mA) |
| Find my phone | Hold the pad for 3 s, or menu → My day: the phone plays its alarm tone and buzzes, even on silent, until you tap the clip |
| SOS | Hold the pad for 5 s: a five-second countdown you can stop with a tap, then the phone texts your contact where you are. Switch it off in menu → Settings, or leave the contact empty in the app |
| You forgot your bag! | The phone walks away while the clip is awake: the clip beeps and shows it, and the phone buzzes too. The clip says nothing when it goes to sleep on purpose |
| Busy mode | Menu → My panda: the panda puts headphones on, and reminders and hellos stay quiet |
| Bamboo stack | Menu → Games: a piece of bamboo slides across the top, tap to drop it on the pile. Only the part that lands stays, so it gets narrower; the high score lasts until the clip is switched off (`stack.cpp`) |
| Silent hours | Between the two hours you set, alerts flash the screen three times instead of beeping (an SOS still beeps) |
| Info | Menu: version, phone link, which app is playing, phone battery, clip battery voltage |
| Power off | Menu: deep sleep straight away (tap to turn on). The slide switch cuts the power completely |
| Messages | Short pop-ups: "Next", "Previous", "Phone not connected", "Open the Bag Clip app" |

## Pre-flight checklist (do in order, before closing the case)

- [ ] **1. USB & board:** plug in, select ESP32C3 Dev Module + USB CDC On Boot Enabled + Minimal SPIFFS partition, upload a blink/serial test. COM port shows up, upload clean.
- [ ] **2. OLED & touch:** jumper-wire OLED + TTP223, flash `bag_clip` (with `BATT_FITTED 0`, the default). OLED shows "Bag Clip v3.2.0" then "Set me up!"; TTP223 LED lights when touched; holding it 1.5 s opens the menu (tap to move, hold to choose).
- [ ] **3. App + Bluetooth:** install the app, do its three steps (PIN on the OLED), play a song in Spotify. Title, artist, album art and times within ~1 s; long titles scroll smoothly. Turn the phone screen off: the clip keeps updating. Hotspot and Wi-Fi can stay off.
- [ ] **4. Touch, dim & sleep:** 1 tap pauses/plays, 2 taps skip, 3 taps go back (on the phone, within ~0.5 s). Pause: animated panda after 10 s (blinks, waves, eats bamboo, smooth with no stutter), dims and freezes on the "zzz" picture after 8 s more, screen goes off 60 s after dimming (the next tap only turns it on), sleeps after 5 min. A tap while dimmed restarts the animation at full brightness. Tap → wakes, and the app reconnects within a few seconds.
- [ ] **5. Battery.** Do these in order; the first two happen **before the cell is connected to anything**.
  - [ ] **5a. Change the TP4056's charge resistor (R3).** See safety rule #0. A stock module ships with R3 = 1.2 kΩ ("122") = **1000 mA**, which is 2.2C into this 450 mAh cell: heat, swelling, fire risk. Replace it with **4.7 kΩ** ("472", ~270 mA) or 3 kΩ ("302", ~400 mA) and measure the new resistor in place before going on. If you can't do that SMD rework, stop and buy a module already set for a small cell — do not charge the cell on an unmodified board.
  - [ ] **5b. Measure the parts.** Cell leads, red − black: **3.6–4.0 V** (if it reads backwards, the leads are reversed — connecting them that way to B+/B− destroys the protection chip and heats the cell). The diode, forward: **0.15–0.30 V** for the Schottky you want; 0.6–0.7 V means it's an ordinary silicon diode, which browns the clip out early — swap it. Each divider resistor: **98–102 kΩ**. With USB in and no cell fitted, TP4056 B+ → B− must read **0 V**; if it reads 5 V the module is faulty.
  - [ ] **5c. Solder, cell leads last.** USB unplugged. TP4056 + switch + diode (stripe towards the ESP32) + the two divider resistors + the 100 nF cap, then remove the power LED (Step B3), then the cell's two leads one at a time, cut to different lengths so they can't touch.
  - [ ] **5d. First power-up with the meter in series at the switch.** Expect 30–50 mA awake and under 1 mA asleep. Abort on anything over 200 mA or any warmth. Check the 5V pin reads the cell voltage minus 0.2–0.35 V (the diode drop) and 3V3 reads 3.25–3.35 V.
  - [ ] **5e. Set `BATT_FITTED 1`, flash, and calibrate `BATT_CAL`** against the multimeter at about **3.7 V**, not 4.0 (the correction is gain-only, so calibrate near the voltage that matters).
  - [ ] **5f. Find the real brownout** and update `BATT_CRITICAL_MV`: note the cell voltage at which 3V3 drops below 3.0 V, and set the constant 100 mV above it. It currently ships at 3600 as a provisional value.
  - [ ] **5g. Charge test, attended, case open.** 250–400 mA into the cell, TP4056 LED red while charging and blue when full, nothing above ~45 °C. Charge with the switch **OFF**, or the clip loads OUT+ and the charger may never latch its end-of-charge.
  - [ ] **5h. Diode check.** With the switch ON, plug USB into the ESP32: the clip keeps running and nothing gets warm — that is the diode doing its job of keeping USB out of the LiPo.

### Stage 2 touch: what was learned

Two bench sketches are kept, because they fail in different ways: `firmware/touch_test` shows what GPIO 3 reads **on the OLED** in big letters (use it when the screen works), and `firmware/touch_test_serial` reports over serial plus the onboard LED and scans the other candidate pins (use it when the screen is dark or the signal wire may be in the wrong hole). (2 Dec 2026)

The TTP223 is wired to GPIO 3 through the breadboard and **touch is confirmed working** with `firmware/touch_test`. From the bench session, so none of it is re-derived next time:

**Settled — don't re-test these:**

- **The TTP223 works and is in the right mode.** Its LED lights *only* while a finger is on the pad, and on this module the LED is driven from the output pin, so the output idles LOW and rises on touch: **active-high, momentary**, both solder pads open. That matches the firmware exactly — `INPUT_PULLDOWN` (`bag_clip.ino:254`), `digitalRead(TOUCH_PIN) == HIGH` means pressed (`:157`), `RISING` interrupt (`:284`). **Nothing to bridge, no soldering iron needed.**
- **Pinout of the module:** labels are `GND`, `I/O`, `VCC`, and **`I/O` is the MIDDLE pin**. `GND` sits beside solder pad `A`, `VCC` beside pad `B` — the reliable way to tell the outer two apart when the silkscreen is hard to read.
- **GPIO 2 always reads HIGH. This is normal, not a fault.** It's an ESP32-C3 boot strapping pin with an external pull-up on the SuperMini, which overrides the internal pull-down. It shows up in any pin scan and is pure noise — it cost an hour on 2 Dec.

- **GPIO 3 and its press-fitted header pin are fine.** Bridging `3V3` to the pin by hand drives it HIGH, and the touch pad does the same once `I/O` is wired to it. `TOUCH_PIN 3` stands; no need to move the pin. (While a `3V3` jumper is bridged onto GPIO 3, the TTP223's LED sits on permanently because its output is being held high from outside — expected, and a reason not to leave that jumper in place, since the sensor pulling low against it is a short through its output transistor.)

**What took the time, and how to avoid it next time:**

- **Debug one wire at a time, from the pin outwards.** Hours went on the breadboard and the sensor while the real gap was the `I/O` wire. The test that cuts through it: bridge `3V3` straight to the GPIO pin with the sensor removed. If that registers, everything from the pin inwards is good and only the wire is left.
- **The blue onboard LED is the best instrument on this board** — far more reliable than the IDE's serial monitor, which swallowed output repeatedly. It's **active-low**: steady-on means "nothing on the pin", and it goes **out** on a touch.
- **Still to confirm for stage 2:** the OLED dropped off the bus during the rewiring (`nothing answered` on the I2C scan — usually `VCC` and the `3V3` feed landing in different breadboard columns, since each column of five is its own island). Reconnect it, flash `firmware/bag_clip` **from this repo**, and check the greeting plus hold-1.5 s for the menu.

**Diagnostic sketches:** `firmware/touch_test_serial/touch_test_serial.ino` for the serial-and-LED version used in this session, and `firmware/touch_test/touch_test.ino` for one that shows the reading on the OLED instead (handy now that the screen works). In the serial one the onboard LED mirrors GPIO 3 (it's **active-low**, so steady-on means "nothing here" and it goes **out** on a touch), it prints a heartbeat every 500 ms whether or not anything changed, counts rising edges, and scans the other candidate GPIOs.

**Wiring diagrams:** `docs/images/stage2_wiring.svg` (with power rails), `docs/images/stage2_wiring_rows.svg` (breadboard with no rails, using two columns as the 3.3 V and ground nodes), `docs/images/breadboard_rails.svg` (what's joined to what inside a breadboard).

**Build from the command line** (avoids the Arduino IDE's serial monitor, which was unreliable all session):

```
arduino-cli compile --upload -p COM7 -b esp32:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=min_spiffs firmware/touch_test_serial
arduino-cli monitor -p COM7 --config baudrate=115200
```

**Firmware provenance warning:** the build on the board on 2 Dec printed `OLED not found at 0x3C. Scanning the bus...` and `second begin() worked`. **That code is not in this repo** — `uiBegin()` in `ui.cpp:47` tries `display.begin()` once and returns false, with no scan and no retry. Before stage 2 is signed off, flash `firmware/bag_clip` from this repo so the behaviour being tested matches the source.

## Build check

There is no Arduino or Android toolchain in the cloud workspace, so `.github/workflows/build.yml` does it on GitHub for every push:
- **Firmware**, twice: for the 0.96" SSD1306 and for the 1.3" SH1106 (`OLED_TYPE=1`, artifact `bag_clip-firmware-ble-sh1106`). ESP32 core 3.1.1, NimBLE-Arduino 2.1.0, Minimal SPIFFS partition. Each `.bin` is attached.
- **Android app**: built from `phone-app-rn/` (Expo prebuild + Gradle release). The APK is attached as `my-petpanda-app` and published on the `app-latest` pre-release.

A green check means it compiles; it doesn't test behaviour on real hardware or a real phone.

## Firmware notes (v3)

- **Bluetooth only.** The Wi-Fi, HTTPS, Spotify, JPEG and web-server code was removed on 1 Dec 2026, along with the browser settings page: ~810 lines and 13 KB of root certificates. The clip needs none of it, and the Android app does the settings job.
- **Taps go to the phone.** The clip sends `toggle`/`next`/`prev` as a BLE notification; the app calls play/pause/skip on the active media session (or sends a media key if no player is open, which resumes the last one). The play icon flips immediately and the phone's next update confirms it.
- **Progress bar** is interpolated on the clip between updates; the app re-syncs the position on every play/pause/seek and every 30 s.
- **Album art** is dithered on the phone (same Floyd–Steinberg + contrast stretch as v2's on-clip decoder), so the clip just copies 128 bytes.
- **Text:** the app strips accents ("Beyoncé" → "Beyonce") and turns other non-ASCII characters into `?`, since the OLED font is ASCII only.
- **Low power:** 80 MHz CPU, slow BLE connection parameters after pairing and slower still when idle (`BLE_IDLE_*`), +3 dBm transmit power (`BLE_TX_POWER_DBM`), screen off after dimming (`SCREEN_OFF_SEC`), unchanged frames not re-sent, a dozing main loop woken by a touch interrupt (`LOOP_IDLE_MS`), slower advertising (every 250–500 ms) while waiting for the phone, deep sleep after the sleep time even while connected. The app doesn't request its own connection speed, so the clip's slow setting stays in force.
- **Pairing:** LE Secure Connections with a random 6-digit PIN on the OLED. Every characteristic needs a PIN-paired link; pairing without the PIN is refused, and a connection that hasn't paired within 45 s is dropped (the clip keeps advertising until your phone is paired, so a stray device can't lock it out). Nobody nearby can see what you play or skip your songs.
- **Stuck pad:** if the pad is still pressed when the clip goes to sleep (squashed in the bag), it checks again every minute with the screen off instead of waking over and over.
- Carried over from v2: smooth time-based scrolling, tap queue, battery gauge and calibration, panda idle screen (now animated), settings in flash, sleep/wake on the touch pad, low-battery shutdown.

## Known risks / open questions

- **Not tested on hardware or a phone yet.** Library APIs (NimBLE-Arduino 2.x, ESP32 core 3.x) are pinned in the build check; older versions (NimBLE 1.x, core 2.x) won't compile.
- **Android only** for the Bluetooth-only mode (see "iPhone" above).
- **Background killing:** some Android skins stop background apps despite notification access. If the clip stops updating with the phone screen off, set the app's battery use to *Unrestricted* (and *Autostart* on Xiaomi). If Android does unbind the app's listener, it asks to be reconnected straight away, and again whenever you open the app.
- **Sideloaded app on Android 13+** needs *Allow restricted settings* before notification access can be switched on (see the app setup steps).
- **Next up** only shows when the playing app shares its queue with Android. Many apps do; Spotify may or may not depending on version. Everything else works without it.
- **Pairing a second phone / a new phone:** remove *BagClip* from the old phone's Bluetooth list and pair again from the new one. The clip keeps up to a few bonds.
- **Battery icon accuracy:** voltage-based, ±10 %. It reads a bit low under load and a bit high while charging.
- **GPIO 8 is the SuperMini's onboard LED and a boot strapping pin.** With the OLED's pull-ups it boots fine; the LED may flicker with I2C traffic. GPIO 9 is the BOOT button, so don't hold it while powering on.
- **Battery into the 5V pin through a diode:** the onboard regulator needs ~3.2 V+ at the 5V pin and the diode drops ~0.3 V, so the last ~10–15 % of the LiPo isn't usable (the clip sleeps at 3.5 V battery). An "ideal diode" chip would lose almost nothing, but needs SMD soldering.
- **Bluetooth power:** advertising and the slow connection add a little drain while awake; both stop completely in deep sleep. Automatic light sleep between radio events would save more but isn't enabled in the stock Arduino core; a possible later improvement.
