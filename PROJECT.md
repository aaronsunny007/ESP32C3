# ESP32-C3 Spotify "Now Playing" Bag Clip

A wearable clip that shows the song playing on your phone on a small OLED screen, with album art, what's playing next and a battery gauge. Tap once to play/pause, twice to skip, three times to go back. When nothing is playing it shows a little animated panda (blinks, waves, eats bamboo, dozes off), dims, and then sleeps (tap to wake). Runs on a rechargeable LiPo.

**Since v3 the clip talks to your phone over Bluetooth only.** No Wi-Fi, no phone hotspot, no Spotify developer keys. A small Android app (`phone-app/`) sends the song to the clip and plays/pauses/skips when you tap the clip. Wi-Fi is still in the firmware as an optional build setting, off by default.

Source of truth for the hardware: *Spotify Bag Clip Complete Guide v6* (in `docs/`). This file summarises it, tracks progress, and records where the firmware differs from the PDF.

## Status

| Stage | State |
|---|---|
| Project file + firmware v1 saved | Done (25 Nov 2026) |
| Firmware v2 (Bluetooth setup, battery, panda, album art, queue, settings, OTA) | Written 25 Nov 2026, superseded by v3 |
| Firmware v3: Bluetooth only + Android app (Wi-Fi optional, off) | Written 25 Nov 2026. Firmware and APK build on GitHub (see "Build check"), **not yet tested on hardware or a phone** |
| Animated idle panda + GIF converter (`tools/gif_to_frames.py`) | Written 25 Nov 2026. Compile checked on GitHub, **not yet seen on a real OLED** |
| Parts ordered | Main parts ordered 24–25 Nov 2026 and **arrived 29 Nov 2026** (see "Parts"). Second shop run 29 Nov: **1.3" SH1106 OLED** (pins VCC, GND, SCK, SDA; no header soldered), jumper wires (M-M, F-F), 5 × 1N5819-type diodes, 5 resistors (look like 100 kΩ, to measure), a buzzer that turned out **active** (one tone only), multimeter. The ₹251 soldering kit **arrived defective and was returned** (30 Nov). Third shop run **arrived 1 Dec 2026** (₹555): 830-point breadboard with power rails, 20 × M-F jumper wires, soldering iron, 50 g cored solder wire, flux paste. The ESP32 and OLED headers are still unsoldered, but the iron is now in hand. **Still to buy:** see "Still to buy" below |
| Pre-flight stage 1: USB & board | **Passed 29 Nov 2026** (Blink on GPIO 8, core 3.1.1). Notes: the first USB-C cable was charge-only; COM3–6 on the laptop are Bluetooth, the ESP32 is COM7; the factory firmware boot-looped, so the first upload needed BOOT held while plugging in, with Erase All Flash on |
| Pre-flight stage 2: OLED & touch | **Screen works** (29 Nov 2026, 1.3" SH1106 at 0x3C, wires press-fitted, no solder; firmware shows the greeting and advertises over Bluetooth). Touch pad not wired yet: waiting for a breadboard |
| Pre-flight stage 2: OLED & touch | To do |
| Pre-flight stage 3: install app, pair, song shows on the clip | To do |
| Pre-flight stage 4: touch, dim & sleep | To do |
| Pre-flight stage 5: battery smoke test + battery level | To do |
| Enclosure + final assembly | Panda case designed 29 Nov 2026, reshaped 30 Nov 2026 (`case/`: round-headed white front with one black mask piece and nose glued on, black back with ears, paw sound grille, engraved blush). 1.3" body 42.6 x 57.7 x 19 mm. **Not ordered yet.** A quote on iamRapid came to ₹366 incl. delivery (FDM PETG, front white, back black). Assembly to do |

**Next step:** solder the headers onto the ESP32-C3 and the 1.3" OLED (use the new breadboard as a jig: push the header strips into it pins-down, sit the board on top, solder from above). Then wire the TTP223 on the breadboard and finish pre-flight stage 2. Stages 3–4 follow with no further soldering. Meanwhile, install the Android app from the latest GitHub build on the Pixel and check it still shows the song after an hour with the phone locked.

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
| Settings (brightness, dim, sleep, scroll speed, album art) | App (or the phone page) → clip over BLE |
| Phone battery % | App → clip, shown on the info screen |
| Pairing | Once, with the 6-digit PIN shown on the clip. Everything after that is encrypted |
| Firmware updates | Over Bluetooth from the app (Settings → Clip firmware, from firmware 3.5.0 on), or USB cable |

What you gain: no hotspot, no Spotify developer app or keys, no Premium needed for the controls (they go through the Spotify app on your phone, so Free works with its usual skip limits), works with **any** music app, and both the phone and the clip use less battery.

What you give up: the phone needs the Bag Clip app, and it has to be within Bluetooth range (a few metres; fine in a bag).

**Battery on the clip.** With Wi-Fi off the CPU runs at 80 MHz, and after pairing the clip asks for a slow connection (an exchange every 100–150 ms; the clip may skip up to 4 of them when idle). The OLED is now one of the bigger loads. Firmware 3.2.0 adds four more savings: (1) a minute after the panda dims, the **screen switches off** while staying connected, and a tap turns it straight back on (that tap does nothing else); (2) a picture is only sent to the screen when it changed; (3) after 15 s with nothing playing and no touch, the clip asks for an **even slower connection** (every 500 ms, may skip 2), and goes back to the fast one on a touch or when a song plays; (4) the radio sends at +3 dBm instead of +9, and the main loop dozes for 100 ms at a time while the screen is dim or off (a touch interrupt wakes it at once). The chip's automatic light sleep isn't available, because the Arduino ESP32 build has power management switched off. When nothing has played for the sleep time (default 5 min) the clip goes into deep sleep **even if the phone is connected**; tap it and the app reconnects by itself within a second or two. Real numbers still need measuring on the hardware.

### iPhone

**iPhone can't do this.** iOS doesn't let an app read what other apps (Spotify, Apple Music) are playing, and doesn't let it press their buttons, so there is no way to write the companion app for iPhone. (Apple's own protocol for this, AMS, works for Bluetooth accessories, but it's a different design; noted as a possible future step.) On an iPhone the options are Wi-Fi mode with Spotify keys (below), or the v2 firmware from git history.

### Optional Wi-Fi mode (off by default)

Set `WIFI_MODE 1` at the top of `firmware/bag_clip/config.h` to compile Wi-Fi back in. It then:
- joins a saved Wi-Fi network (added from the phone page over Bluetooth, up to 5),
- serves the settings page at http://bagclip.local and accepts over-the-air firmware updates,
- if you fill in Spotify keys in `secrets.h`, reads Spotify directly whenever the phone app isn't connected (the v2 behaviour: album art from Spotify, queue, Premium needed for controls). With the keys left empty, Wi-Fi is only used for OTA and the web page.

Wi-Fi mode needs `secrets.h` (copy `secrets.example.h`; at least change `ADMIN_PASSWORD`) and the ArduinoJson and TJpg_Decoder libraries. It uses a lot more battery on the clip, so turn it on only when you need it.

## Files

```
esp32c3/
├── README.md                 ← quick start
├── PROJECT.md                ← this file
├── .gitignore                ← keeps secrets.h and build output out of git
├── .github/workflows/build.yml ← builds the firmware (both modes) and the Android app on every push
├── docs/
│   ├── Spotify_Bag_Clip_Complete_Guide_v6.pdf
│   └── images/panda_idle.gif, panda_idle_preview.gif, panda_poses.png
├── firmware/bag_clip/        ← the firmware (one Arduino sketch, several tabs)
│   ├── bag_clip.ino          ← setup/loop, touch, sleep, sending taps to the phone
│   ├── config.h              ← pins, timings, defaults, WIFI_MODE switch  (edit for hardware changes)
│   ├── ble_link.cpp/.h       ← Bluetooth service: song in, taps out, settings, status
│   ├── ui.cpp/.h             ← every screen, icons, scrolling
│   ├── panda_anim.h          ← idle-screen animation frames, generated (swap for your own GIF)
│   ├── battery.cpp/.h        ← battery voltage and %
│   ├── settings.cpp/.h       ← settings (and Wi-Fi list) stored in flash
│   ├── state.cpp/.h          ← shared state between tasks
│   │   — only compiled in Wi-Fi mode —
│   ├── wifi_link.cpp/.h      ← Wi-Fi connection and the Spotify polling task
│   ├── spotify.cpp/.h        ← Spotify Web API (now playing, queue, controls, art)
│   ├── art.cpp/.h            ← album art JPEG → black-and-white thumbnail
│   ├── web_portal.cpp/.h     ← settings web page + OTA
│   ├── certs.h               ← root certificates for Spotify's HTTPS
│   └── secrets.example.h     ← copy to secrets.h (Wi-Fi mode only)
├── phone-app/                ← the Bag Clip Android app (Kotlin, no extra libraries)
│   └── app/src/main/java/com/bagclip/app/
│       ├── MainActivity.kt   ← setup steps, status, clip settings
│       ├── MediaListener.kt  ← reads what's playing, handles taps from the clip
│       ├── ClipLink.kt       ← Bluetooth connection to the clip
│       └── ArtDither.kt      ← cover → 32×32 black-and-white thumbnail
├── case/                     ← panda case to 3D print: panda_case.scad (OpenSCAD), stl/ (ready to upload), README.md
├── phone/index.html          ← optional settings page in the browser (Web Bluetooth)
└── tools/
    ├── gif_to_frames.py      ← turn any GIF into panda_anim.h (the idle animation)
    ├── png_to_bitmap.py      ← turn a still picture into an OLED bitmap
    └── draw_panda.py         ← draws the default animated panda (docs/images/panda_idle.gif)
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

**Piezo buzzer (optional, for sound):** GPIO 10 → 100 Ω resistor → piezo (+, red) → piezo (−, black) → GND. It must be a **passive** piezo (a bare piezo disc, or a "passive buzzer"). An active buzzer only ever makes one tone. Without the 100 Ω it still works, just with no protection for the pin. In the case, a 12 mm disc sits between three nubs on the inside of the left wall (seen from the front), behind a paw-shaped sound grille; glue it round the edge only. (The 0.96" body keeps 9 mm head corners for this reason: a 12 mm corner would leave no flat wall for the disc.)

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
        ├──────────── GPIO 4   (optional: 100 nF capacitor from GPIO 4 to GND)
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
- Partition Scheme: **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)** (needed for Wi-Fi mode's OTA; harmless otherwise, so keep it for both)

**Libraries** (Library Manager):

| Library | Version | Needed for |
|---|---|---|
| Adafruit SSD1306 + Adafruit GFX Library | latest | always |
| Adafruit SH110X | latest | only for the 1.3" OLED (`OLED_TYPE OLED_SH1106` in `config.h`) |
| NimBLE-Arduino (h2zero) | **2.x** | always |
| ArduinoJson (Benoit Blanchon) | **7.x** | Wi-Fi mode only |
| TJpg_Decoder (Bodmer) | latest (1.1.x) | Wi-Fi mode only |

The default Bluetooth-only build needs **no `secrets.h`**, no Spotify keys and no passwords. Just open `firmware/bag_clip/bag_clip.ino` and upload.

### Phone app (Android 8 or newer)

Your phone: **Google Pixel** (stock Android 13+). No background-killer settings needed; do the *Allow restricted settings* step below.

1. **Get the APK.** On GitHub open **Actions → Build firmware and app**, click the latest green run, and download **bag-clip-app** at the bottom (a zip with `app-debug.apk` inside). On the phone: sign in to GitHub in Chrome first (artifact downloads need it), then **Files → Downloads → tap the zip → Extract**. Each build is kept for 90 days. Or build it yourself: open `phone-app/` in Android Studio and press Run.
2. **Install it.** Copy the APK to the phone and open it. Android asks to allow installing from that app (Files / Chrome): allow it. Play Protect may warn that it's an unknown app; choose *Install anyway*. **Updating later:** every build is signed with the same key (`phone-app/app/bagclip-debug.keystore`), so a newer APK installs straight over the old one and keeps all the permissions below. No uninstall needed.
3. **Open Bag Clip** and do the three steps on its screen:
   1. **Allow Bluetooth** (Android asks for "Nearby devices").
   2. **Allow reading what's playing**: switch on *Bag Clip* in the *Notification access* list. Android calls it that because media info comes through the same door; the app ignores your notifications' content. **Android 13+:** for apps installed from a file this switch is greyed out at first. Go to *Settings → Apps → Bag Clip → ⋮ (top right) → Allow restricted settings*, then switch it on.
   3. **Find my clip**: tap the clip to wake it, tap the button, and type the **6-digit PIN** the clip shows when your phone asks. (Android 8–11: switch **Location** on in quick settings while searching; those versions only find Bluetooth devices with Location on.)
4. Optional but recommended: **Let it run in the background** → set Bag Clip to *Unrestricted*. Xiaomi/Redmi/POCO, Oppo/Realme, Vivo and some Samsung phones kill background apps aggressively; on Xiaomi also enable *Autostart*.
5. Play a song in any app. Title, artist, album art and progress appear on the clip within a second or so.

**Before the hardware arrives (one-hour test):** do steps 1–3.2 (skip *Find my clip*), play a song, check the app's screen shows it, lock the phone for an hour, then open the app again: it should still show the right song. That proves the phone half works.

The app keeps running in the background on its own (Android keeps apps with notification access alive), reconnects whenever the clip wakes up, and follows whichever app is playing.

### Bluetooth protocol (for nRF Connect or your own app)

Service `b4c1a000-6f1a-4a8e-9c3e-2f5d7a0e1c00`. All characteristics need the PIN pairing first (plain "Just Works" pairing is refused), and a connection that hasn't paired within 45 s is dropped. Text is UTF-8.

| Characteristic | Direction | Format |
|---|---|---|
| `b4c1a002…` Settings | read / write | `brightness=200;dim=8;sleep=5;scroll=3;art=1;sound=2` (any subset; sound 0 off, 1 low, 2 high) |
| `b4c1a003…` Control | phone → clip | `toggle`, `play`, `pause`, `next`, `prev`, `refresh` (the clip passes them on to the app); `ring` / `ringstop` (Ring my clip, handled on the clip) |
| `b4c1a004…` Status | read / notify | `fw=`, `mode=`, `bat=`, `mv=`, `usb=`, `app=`, `playing=`, `title=`, `oled=` (`ssd1306` = 0.96-inch screen, `sh1106` = 1.3-inch) … lines |
| `b4c1a005…` Now playing | phone → clip | newline-separated `key=value`, any subset: `title`, `artist`, `next`, `dur` (ms, 0 = unknown length), `pos` (ms), `play` (1/0), `app`, `pbat` (%), `time` (the phone's local time in seconds since 1970, shifted into its time zone: the clip's clock), or `clear=1` for nothing playing. Up to 512 bytes |
| `b4c1a006…` Album art | phone → clip | exactly 128 bytes: 32×32, 1 bit per pixel, rows top to bottom, MSB = leftmost, 1 = lit. An empty write (0 bytes) clears the art; longer writes are rejected |
| `b4c1a007…` Buttons | clip → phone (notify) | `toggle`, `next`, `prev`, `refresh` when the pad is tapped. Subscribing marks the app as linked |
| `b4c1a001…` Wi-Fi | read / write | Wi-Fi mode only: `add` ⏎ `SSID` ⏎ `password`, or `del` ⏎ `SSID` |
| `b4c1a009…` Firmware update | phone → clip | Binary requests for a firmware update, see "Firmware update over Bluetooth" below. Needs the PIN pairing |
| `b4c1a00a…` Firmware update status | read / notify | `idle`, `erasing`, `ready`, `receiving <bytes>`, `checking`, `done`, or `err <reason>` |
| `b4c1a008…` Reminders | phone → clip | The whole list, one `<clock seconds>|<message>|<repeat minutes>|<sound 1 or 0>` per line (up to 8 lines; message up to 24 ASCII characters, no `|`; repeat 0 = once, otherwise 5 to 525600). Clock seconds are the phone's local time, as for `time=`. Send the list again after every change and on every connect. Up to 512 bytes |

### Firmware update over Bluetooth

From firmware 3.5.0, the Android app can install a new firmware on the clip without a cable: Settings → Clip firmware → **Install a firmware file**, pick the `.bin` file, check it, then **Install**. The clip must be awake and near the phone, and the app stays open until it says done. The new firmware starts about 1.5 s after "done". Settings, reminders and the pairing are kept (they live in flash outside the firmware slots). How long a 0.7 MB image takes over the air is not measured yet.

The `.bin` files come from the **firmware-latest** pre-release on GitHub (one per screen: `bag_clip-ble-ssd1306.bin` for the 0.96-inch screen, `bag_clip-ble-sh1106.bin` for the 1.3-inch one). The app refuses a file for the other screen, and any file that isn't an ESP32-C3 Bag Clip image.

How it works (`firmware/bag_clip/ota.cpp`, `FirmwareUpdate.kt`). Every request is written to the update characteristic, and all of them need the PIN pairing:

| Request | Bytes |
|---|---|
| Begin | `0x01`, image size (u32 little-endian), CRC-32 of the whole image (u32 LE) |
| Data | `0x02`, byte offset (u32 LE), then up to 200 bytes of image |
| Finish | `0x03`, CRC-32 (u32 LE) |
| Abort | `0x04` |

The clip erases its spare partition after Begin (a few seconds; the phone polls the status until it says `ready`), writes each piece in order, and checks the CRC and the ESP32-C3 image header at Finish before it switches the boot partition. Any problem (a wrong size, a piece out of order, a bad CRC, the phone going out of range) is refused, and the clip keeps the firmware it has. While an update runs the clip stays awake, and the connection is kept at about 15 ms for speed.

Limits to know about:
- **Trust:** the image is not signed. Anyone who has the PIN can install any firmware, the same as they can change the settings. Pair only with your own phone.
- **No automatic rollback:** a firmware that installs but misbehaves is not reverted by the clip. If that happens, flash over USB (the cable is always the way back).
- **Needs firmware 3.5.0 on the clip.** Older firmware has no update characteristic, so its first update is over USB.

### Reminders

The app sets reminders with a date, a time, a short message, an optional "beep on the clip" tick (on by default) and an optional "repeat every N minutes/hours/days" (5 minutes to 1 year). The clip keeps the list in flash, so it works without the phone. When one is due, and it has sound on, it beeps (`SND_REMINDER`, repeated every 1.2 s for 5 s, follows Menu → Sound) and shows the message until the pad is tapped (or after a minute). A repeating one then moves on to its next time and stays in the list; a one-off is marked fired. It wakes from deep sleep for the next one (a timer, at most once a day). A reminder more than 5 minutes overdue when the list arrives is marked done without a beep (a repeating one just moves on to its next time). Menu → Reminders shows the upcoming ones. The phone shows its own notification at the same time, and moves a repeating reminder on to its next time too. The list is stored in flash under `list2`/`n2` (namespace `reminders`), so a list saved by the 3.3 firmware is ignored until the app sends it again. Lines sent as the older two fields are read as once, with sound on.

### Browser settings page (optional)

`phone/index.html` uses Web Bluetooth (Chrome on Android or a laptop) to show the clip's status and change settings, and in Wi-Fi mode to add Wi-Fi networks. Browsers only allow Bluetooth on `https://` pages, e.g. GitHub Pages. The app does the same job, so you only need this on a laptop or in Wi-Fi mode.

### Wi-Fi mode extras: web page and OTA updates

Only with `WIFI_MODE 1`. Once on Wi-Fi the clip serves **http://bagclip.local** (log in as `admin` with `ADMIN_PASSWORD`) with settings, the Wi-Fi list, play buttons and a firmware upload box. Arduino IDE can also upload over the air (**Tools → Port → bagclip at 192.168.x.x**). GitHub builds attach both `.bin` files (`bag_clip-firmware-ble` and `-wifi`).

To read Spotify directly (no app connected), fill in `secrets.h`: create an app at developer.spotify.com/dashboard with redirect URI `http://127.0.0.1:8888/callback`, get a refresh token with scopes `user-read-currently-playing user-read-playback-state user-modify-playback-state`, and paste the client ID, secret and token. Controls then need Spotify Premium.

### Settings

| Setting | Default | Range | What it does |
|---|---|---|---|
| Brightness | 200 | 1–255 | OLED contrast |
| Dim after | 8 s | 0–3600 (0 = never) | Dims the panda screen when nothing has happened for this long |
| Sleep after | 5 min | 0–240 (0 = never) | Deep sleep when nothing is playing, even while the phone is connected. Tap to wake; the app reconnects by itself |
| Scroll speed | 3 | 1–5 | Long titles scroll at 12 / 20 / 30 / 42 / 60 pixels per second |
| Album art | on | on/off | 32×32 black-and-white thumbnail |
| Sound | High | Off / Low / High | Piezo buzzer volume (`SOUND_DUTY_LOW`/`_HIGH` in `config.h`). Also menu → Sound |

Defaults live in `config.h`; changes from the app, the phone page or the web page are saved in flash.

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
| Menu | Hold the pad 1.5 s. Tap moves to the next item, hold chooses it; inside an item, hold goes back. Closes by itself after 30 s untouched |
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
| Info | Menu: version, phone link, which app is playing, phone battery, clip battery voltage |
| Power off | Menu: deep sleep straight away (tap to turn on). The slide switch cuts the power completely |
| Messages | Short pop-ups: "Next", "Previous", "Phone not connected", "Open the Bag Clip app" |
| Wi-Fi mode only | Connecting / no Wi-Fi / Spotify error screens, OTA progress bar |

## Pre-flight checklist (do in order, before closing the case)

- [ ] **1. USB & board:** plug in, select ESP32C3 Dev Module + USB CDC On Boot Enabled + Minimal SPIFFS partition, upload a blink/serial test. COM port shows up, upload clean.
- [ ] **2. OLED & touch:** jumper-wire OLED + TTP223, flash `bag_clip` (with `BATT_FITTED 0`, the default). OLED shows "Bag Clip v3.0.1" then "Set me up!"; TTP223 LED lights when touched; holding it 1.5 s opens the menu (tap to move, hold to choose).
- [ ] **3. App + Bluetooth:** install the app, do its three steps (PIN on the OLED), play a song in Spotify. Title, artist, album art and times within ~1 s; long titles scroll smoothly. Turn the phone screen off: the clip keeps updating. Hotspot and Wi-Fi can stay off.
- [ ] **4. Touch, dim & sleep:** 1 tap pauses/plays, 2 taps skip, 3 taps go back (on the phone, within ~0.5 s). Pause: animated panda after 10 s (blinks, waves, yawns, smooth with no stutter), dims and freezes on the "zzz" picture after 8 s more, screen goes off 60 s after dimming (the next tap only turns it on), sleeps after 5 min. A tap while dimmed restarts the animation at full brightness. Tap → wakes, and the app reconnects within a few seconds.
- [ ] **5. Battery:** USB unplugged, solder LiPo + TP4056 + switch + diode (stripe towards the ESP32) + the two resistors, remove the power LED (Step B3), set `BATT_FITTED 1` and flash, switch ON. Nothing warm, boots on battery, battery % shows; calibrate `BATT_CAL` against a multimeter. TP4056 LED red while charging / blue when full. Then plug USB into the ESP32 with the switch ON: the clip keeps running and nothing gets warm (the diode is doing its job).

## Build check

There is no Arduino or Android toolchain in the cloud workspace, so `.github/workflows/build.yml` does it on GitHub for every push:
- **Firmware**, twice: the default Bluetooth-only build and the Wi-Fi mode build (ESP32 core 3.1.1, NimBLE-Arduino 2.1.0, ArduinoJson 7.2.1, TJpg_Decoder 1.1.0, Minimal SPIFFS partition). Each `.bin` is attached.
- **Android app**: `gradle assembleDebug` (Android Gradle Plugin 8.7, Kotlin 2.0, compileSdk 35, minSdk 26). The debug-signed APK is attached as `bag-clip-app`.

A green check means it compiles; it doesn't test behaviour on real hardware or a real phone.

## Firmware notes (v3)

- **Bluetooth only by default.** All Wi-Fi, HTTPS, Spotify, JPEG and web-server code is compiled out unless `WIFI_MODE 1`, which also frees a lot of RAM and flash.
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
- **Memory (Wi-Fi mode):** Bluetooth + Wi-Fi + HTTPS together use a lot of the C3's 400 KB RAM. The firmware keeps only one HTTPS connection open at a time. If you see resets with "alloc failed" on the serial monitor, turn album art off first.
- **Spotify certificates (Wi-Fi mode):** `certs.h` bundles 7 common root CAs. If every request fails with a TLS error, set `SPOTIFY_TLS_INSECURE 1` in `secrets.h` for a bench test and report it.
- **Battery icon accuracy:** voltage-based, ±10 %. It reads a bit low under load (Wi-Fi mode especially) and a bit high while charging.
- **GPIO 8 is the SuperMini's onboard LED and a boot strapping pin.** With the OLED's pull-ups it boots fine; the LED may flicker with I2C traffic. GPIO 9 is the BOOT button, so don't hold it while powering on.
- **Battery into the 5V pin through a diode:** the onboard regulator needs ~3.2 V+ at the 5V pin and the diode drops ~0.3 V, so the last ~10–15 % of the LiPo isn't usable (the clip sleeps at 3.5 V battery). An "ideal diode" chip would lose almost nothing, but needs SMD soldering.
- **Bluetooth power:** advertising and the slow connection add a little drain while awake; both stop completely in deep sleep. Automatic light sleep between radio events would save more but isn't enabled in the stock Arduino core; a possible later improvement.
