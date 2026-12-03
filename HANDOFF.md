# Handoff: where we left off (3 Dec 2026)

Paste this into a new chat (or say "read HANDOFF.md and PROJECT.md in aaronsunny007/esp32c3") to continue.
**Scope: the clip and its 128x64 one-colour OLED only.** No web pages unless the user asks for one.
**Never remove or delete anything (skills, files, features, branches, artifacts) without asking the user first.**

## State right now (read these three lines first)
- **Git:** everything through PR #10 is merged into the default branch `claude/project-thread-q67a4a`. **Nothing is pending** — don't go looking for a branch to merge.
- **Firmware version: 3.2.0** (`FW_VERSION` in `config.h`). The screen shows "Bag Clip v3.2.0" — that is a *successful* flash, not a stale one.
- **Hardware:** pre-flight stage 1 passed; the **1.3" SH1106** screen works on press-fitted wires (0x3C). The touch pad is **not wired** and nothing past the screen has ever run. **Blocked on buying a soldering iron** → no headers → no breadboard → no pad → stages 2-5.

## Known defects (full list and reasoning in `docs/review-2026-12-01.md`)
A five-seat review on 1 Dec found ~60 issues. Fixed so far: the first-pairing race and the reconnect storm in `ClipLink.kt`, the stale-GATT callbacks, the boot battery false-sleep, `BATT_CRITICAL_MV`. **Still open and worth reading before bench work:** the now-playing payload can exceed one ATT write; status notifications go to any subscriber; `settings` is written from the BLE task with no lock. The review doc lists them in the order to tackle them, keyed to pre-flight stages.

**Safety, before any battery work:** a stock TP4056 module charges at ~1000 mA, which is 2.2C into the 450 mAh cell. Change R3 to 4.7 kOhm *before* the cell is ever connected. Solder the cell leads last, one at a time, and meter them first (3.6-4.0 V).

**Sound can't run on the buzzer in hand.** `sound.cpp` drives a *passive* piezo with LEDC tones; the buzzer bought on 29 Nov is **active** (one fixed tone). Everything under Menu → Sound, the tunes, and "Ring my clip" need a passive disc, or an active-buzzer mode adding to `sound.cpp`.

## Removed 1 Dec 2026 (on request, to cut the feature count)
The Wi-Fi half (`wifi_link`, `spotify`, `web_portal`, `art.cpp`, `certs.h`, `secrets.example.h`, the `WIFI_MODE` flag, the Wi-Fi BLE characteristic and the Wi-Fi network list in `settings.cpp`) and the browser settings page (`phone/index.html`). The music player, taps, album art and pairing are untouched: they all run over Bluetooth. What is gone is Wi-Fi OTA (flash over USB), the `bagclip.local` page and the no-app Spotify fallback. v2 is in git history. **Kept, on request:** the menu and every item in it, Sound, the music player screen, the feeding streak, album art, Next up, Ring my clip, the greeting, the idle animation and the `tools/` generators.

## Latest work (30 Nov): the app rebuilt in React Native ("My petPanda")
- **Branch `claude/rn-app`.** New app in `phone-app-rn/` (Expo SDK 58, TypeScript, expo-router). The old Kotlin app in `phone-app/` was **deleted on 3 Dec 2026** at the user's request (it is still in git history). Note it had not yet been tested on the Pixel when it was removed.
- **Screens are React; the engine stays Kotlin.** The Bluetooth link, the music listener and the album-art dithering moved almost unchanged into the local Expo module `phone-app-rn/modules/clip-engine/` (`ClipEngineModule.kt` is the bridge). They keep the same package `com.bagclip.app`, the same key `bagclip-debug.keystore` and the same service class `com.bagclip.app.MediaListener`, so the new APK installs over the old app and keeps the pairing and notification access.
- **Screens:**
  - setup wizard (Bluetooth → music access → find and pair → background → done);
  - Clip: a live preview of the OLED inside the panda case, the clip's battery and firmware from the Status characteristic, and Ring my clip as an extended FAB;
  - Settings;
  - About, with the maker's details.
  Light and dark themes both work.
- **Preview:** `src/oled/` ports `ui.cpp` and is pixel-exact. Jest compares it with firmware-rendered `.pbm` fixtures.
- **Design** ("Panda ink" became "hand block-printed cotton bag"): indigo app bar with a resist-printed bamboo border, kora cotton (light) or indigo cloth (dark), and Baloo 2 headings. The firmware's panda is printed as a pixel block stamp that "presses" on state changes.
  - Product facts: `PRODUCT.md`. Direction: `.impeccable/surfaces/phone-app-rn.md`. Developer notes: `phone-app-rn/README.md`.
  - Launcher name: **My petPanda**. The clip's Bluetooth name stays BagClip.
- **CI:** the new job `android-app-rn` builds artifact **my-petpanda-app** (`app-release.apk`). Every push also publishes it as a plain .apk on the `app-latest` pre-release: https://github.com/aaronsunny007/ESP32C3/releases/download/app-latest/my-petpanda.apk (sign in to GitHub in Chrome first). The old `android-app` job and its `bag-clip-app` artifact were removed with the old app on 3 Dec 2026.
- **Design preview without a phone:** `cd phone-app-rn && npx expo start --web` runs a demo engine. Pick a state with `?demo=connected|nothing|asleep|pairing|setup|setup-music|setup-find`.

## Latest work (30 Nov): firmware 3.3.0, the clip as a daily helper
Branch `claude/panda-clip-features-6lj97u`. All three firmware builds (ble, ble-sh1106, wifi)
and the APK compile; every screen was checked with the new `tools/preview` (see
`docs/images/screens_preview.png`). Nothing tested on hardware yet.

- **Hold meter** replaces "hold = menu": hold the pad and the screen says what letting go will
  do — 1.5 s menu, 3 s ring my phone, 5 s SOS (5 s countdown, tap to stop). Inside the menu a
  hold still chooses / goes back as before. **Three taps on the idle panda = night light.**
- **Menu is now pages**: Music player, Games (Panda run, **Bamboo stack** — new game), My panda
  (Feed, **Outfits**, Motivation, **Busy mode**, Show greeting), My day (**Reminders, Habits,
  Clock, Steps, Weather, Breathe, Flashcards, Notes, Night light, Find my phone**), Settings
  (Brightness, Sound, **Silent hours, Forgot bag, Clip hello, Step goal**), Info, Power off, Exit.
- **Reminders** (`reminders.cpp`, 8 slots, NVS): water / medicine / class / stretch / bedtime.
  The clip sets a deep-sleep timer for the next one, wakes, shows it and goes back to sleep; a
  tap says "done" and ticks the matching habit. **Habits** (`habits.cpp`, 6 slots) keep streaks;
  the longest streak (habits or feeding) dresses the panda: bow tie 3 days, cap 7, scarf 14,
  crown 30 (`drawOutfit()` in `ui.cpp`, drawn in code, no new bitmaps).
- **Phone side** (`Alerts.kt`, `Weather.kt`, `Steps.kt`, `ClipData.kt`): ring my phone on the
  alarm stream (works on silent), SOS text with the last known position, "you forgot your bag"
  notification when the link drops without the clip saying `sleeping`, the weather from
  Open-Meteo for a town you type, and today's steps from the phone's counter. New app sections
  for reminders, habits, flashcards, people/notes, town, step goal, SOS contact, silent hours.
- **New BLE characteristics** (added at the end, Wi-Fi one still last): `b4c1a008` lists
  (`kind=reminders|habits|cards|cards+|note|weather|steps|get`) and `b4c1a009` events
  (`findphone`, `findphonestop`, `sos`, `sleeping`). Settings grew: `quiet,qfrom,qto,leave,
  peers,sos,busy,goal,name`.
- **Clip-to-clip hello** (`peers.cpp`): scans for other clips and waves. **Off by default**
  (menu → Settings → Clip hello), because the clip must keep advertising for it.
- **Optional MPU6050** on the same I²C pins counts steps on the clip itself (`STEP_SENSOR 1`,
  about ₹150).
- `tools/preview/`: builds `ui.cpp` + Adafruit-GFX for a PC and writes a PNG of every screen
  (`./build.sh && ./preview | python3 to_png.py out/`). Use it before flashing.

## Earlier work (27 Nov)
- **Birthday greeting at switch-on** (merged, PR #4): panda in its cap + "Happy birthday Kusuma." -> tap -> the paw takes the cap off -> "From your lovely panda" -> tap -> normal clip. Edit text/animation in `tools/make_oled_panda.py`; `GREETING_ENABLED` in `config.h`.
- **Branch `claude/clip-menu` (NOT merged yet, builds green):**
  - Idle panda redrawn as the birthday panda (`tools/draw_panda.py` -> `gif_to_frames.py --rest 27`).
  - **Menu**: hold 1.5 s opens it; tap = next item, hold = choose, hold inside an item = back; closes after 30 s. Items: Music player, Panda run (was the dino game: panda 20x18 jumping bamboo, leaves +10, day/night every 300, sits and eats at game over, dances on NEW BEST; code still named dino*), Motivation (random line, edit `motivation.h`), Show greeting, Brightness, Sound (Off/Low/High), Info, Power off (deep sleep), Exit. Code: `menu.cpp`, `dino.cpp`, `motivation.h`, drawing in `ui.cpp`.
  - **Sound** (`sound.cpp`, passive piezo on GPIO 10, background FreeRTOS task, LEDC tones): tap clicks, menu blips, Happy Birthday at the greeting, Panda run sounds, feed/giggle/hungry, battery warnings, power-off. App button **Ring my clip** → control `ring`/`ringstop` → 20 s loud ring + "Here I am!" screen, tap stops (ignores mute; only while awake/connected). Setting `sound=0..2` (NVS key `snd`); the app only sends it if the clip's settings already contain `sound=`.
  - **Panda's life** (`pet.cpp`, `mood_img.h` from `tools/make_panda_moods.py`): 1 tap on the idle panda pets it; morning/lunch/night moods from the phone's clock (app sends `time=` local seconds); Feed panda menu item with a daily streak, hungry face if not fed; Now Playing shows the headphone panda dancing in the cover's place every 15 s.
  - **Music player screen** (redesigned): title + artist on top, panda with headphones (`music_img.h` from `tools/make_music_panda.py`, eyes closed and nodding while playing), spinning record, big buttons, progress line, hint alternating with "hold: back to menu".
  - All of this is on the default branch. None of it has ever run on hardware: the menu, Panda run, Feed, the moods and every sound need the touch pad, which isn't wired.
- **Screen previews without hardware:** compile `firmware/bag_clip/ui.cpp` (+ menu/dino) on Linux against Adafruit-GFX with stub Arduino/SSD1306 headers that dump the 128x64 buffer (rebuild the stubs if needed; min/max stubs must return by value).

## Decisions made
- **v3 (Bluetooth-only)** chosen over v2 (Wi-Fi) after a council review. User's phone: **Google Pixel** (stock Android 13+), so v3 works and no background-killer settings are needed.
- **Bench test with a breadboard** (option 1), not the one-part-at-a-time workaround.

## Fixes done (all pushed; firmware is now 3.2.0)
App update stall after disconnect; PIN-only BLE pairing (unpaired links dropped after 45 s); listener `requestRebind`; `BATT_FITTED` flag (0 until the resistors are fitted); stuck-pad sleep loop; settings validation; unknown track length; app connection/MTU/Location fixes; **1N5819 diode** between switch and ESP32 5V (stops USB back-feeding the LiPo); **fixed app signing key** (updates install over the old app); power-LED removal step in docs. Both firmware builds compile (core 3.1.1, NimBLE 2.1.0); GitHub Actions builds firmware + APK green.

## Parts
**Ordered (₹868):** ESP32-C3 SuperMini HW-466AB (headers loose, must solder), blue 0.96" I2C OLED, red TTP223 (leave A/B pads open), TP4056 Type-C (check 6 pads), 450 mAh 602040 LiPo (40 mm long), SPDT slide switch, 4 mm heat-shrink, Walkers 10-in-1 soldering kit.

**Status 3 Dec 2026:** the **ESP32-C3 header pins are soldered** (only those so far) and the 1.3" screen turns on with the firmware running; the OLED is still on press-fitted wires, its own 4-pin header not soldered. Stage 1 passed (Blink), stage 2 half done (screen yes, touch pad not wired). Next: solder the OLED header, then 3 wires to the TTP223 (VCC->3.3, GND->G, I/O->GPIO 3), then the app/pairing test.

**Status 29 Nov 2026:** stage 1 passed (Blink). User has the **1.3" SH1106** screen (pin order VCC, GND, SCK, SDA), so build with `OLED_TYPE OLED_SH1106` (the default in `config.h` since 3 Dec 2026) and order the **1.3" case**. The buzzer they bought is **active** (needs a passive one for tunes; or add an active-buzzer mode). No soldering iron yet: ESP32 header pins and OLED wires still to solder. Windows laptop: COM3–6 are Bluetooth, the ESP32 shows as COM7; Arduino IDE tends to auto-pick "ESP32 Family Device"/S3, so reselect ESP32C3 Dev Module.

**Still to buy (older list):** 400-point breadboard; jumper wire set with M-M, M-F, F-F; 1N5819 diodes; 2 × 100 kΩ resistors; metal badge clip; double-sided foam tape; Kapton/electrical tape (if kit has none); flux (if kit has none); optional 100 nF cap and multimeter; **passive piezo buzzer** (12 mm disc) + 100 Ω resistor for sound (GPIO 10); **1.3" SH1106 I2C 4-pin OLED** (bigger screen, same 128x64: firmware ready and now the default `OLED_TYPE` in config.h; CI builds `bag_clip-firmware-ble`/`-ble-sh1106` for it and `-ble-ssd1306` for the 0.96"; case a few mm bigger).

## Guides
- Panda case (`case/README.md`): two parts, white front + black back with ears, click together. The back STL also holds 3 small black face pieces (two droopy eye patches round the screen, pinned + glued; a nose in a pocket) so it looks like a panda; the user chose this simple look over the arms/tail/bamboo version. STLs for 0.96" and 1.3" in `case/stl/`; source `case/panda_case.scad` (OpenSCAD, fit checks built in). User has no 3D printer → online print service. Measure screen glass offset, battery, TP4056 before ordering. **Not ordered yet** (the user made an iamRapid quote, ₹366 incl. delivery for PETG white front / black back, but didn't order). Main parts arrived 29 Nov 2026. Pick 0.96" or 1.3" files to match the screen; the 1.3" screen is only needed for the 1.3" case.
- 3D build guide (private): https://claude.ai/artifact/6hmrLLUdS83oHmUgmjvU4m — A bench test, B final soldered wiring, C assembly; app install; soldering basics.
- Design skill: Impeccable v4.12.0 (pbakaus/impeccable) lives in `.claude/skills/impeccable` with 5 agents in `.claude/agents` and its hooks in `.claude/settings.json` (checks UI files after edits; engine binary downloads once into `~/.impeccable/bin/`). For the Android app and web pages, not the OLED. Update with `npx impeccable update`. `/impeccable init` not run yet.
- Other repo skills: `.claude/skills/3d-printing` (TrillyD13/3d-printing-skill: STL checks, print prep; don't start its `server/`, it runs code unsandboxed) and `.claude/skills/design-taste-frontend` (tasteskill 2.5.1, web pages; 40 MB with stock photos). `.claude/settings.json` also enables Anthropic's plugins from the `anthropics/skills` marketplace: document-skills (Word/Excel/PowerPoint/PDF), example-skills, claude-api, academy-guide, discernment-nudge (adds follow-up questions to long answers; disable it there if unwanted).
- UI/UX Pro Max v2.15.0 (nextlevelbuilder/ui-ux-pro-max-skill), enabled as a plugin in `.claude/settings.json`: 7 skills (ui-ux-pro-max: styles, palettes, fonts, UX rules incl. Jetpack Compose; design-system, ui-styling, design, brand, banner-design, slides). Its logo/icon generators need a Gemini API key (none set); fetch-background downloads Pexels photos.
- Bencium marketplace (bencium/bencium-marketplace), 18 plugins enabled in `.claude/settings.json`: design (controlled/innovative/impact UX designer, design-audit, design-qe, typography, relationship-design), thinking (negentropy-lens, renaissance-architecture, human-architect-mindset, vanity-engineering-review), adaptive-communication (adapts reply style), bencium-code-conventions, bencium-aeo, insurgent-campaign, hungarian-humanizer, eu-ai-act-reviewer, bencium-loop (9 `/bencium-*` commands; its hooks stay silent unless `.harness/` exists). Not installed: bencium-harness (deprecated alias of bencium-loop) and emotion-statusline (calls Haiku every turn; status line not shown in the cloud app): ask the user.
- Vercel skills (vercel-labs/agent-skills, pinned in `skills-lock.json`, update with `npx skills update -p`): web-design-guidelines (UI/accessibility review), writing-guidelines, vercel-react-best-practices, vercel-react-native-skills, vercel-composition-patterns, vercel-react-view-transitions, deploy-to-vercel, vercel-cli-with-tokens, vercel-optimize. The project has no React or Vercel site, so only the two guideline reviews apply today.
- App install: Chrome on Pixel, sign in to GitHub → Actions → latest green "Build firmware and app" → artifact **my-petpanda-app** → Files → Extract → install `app-release.apk` → Settings → Apps → My petPanda → ⋮ → Allow restricted settings → in app: Allow Bluetooth, Allow reading what's playing (skip Find my clip for now).

## Bench test wiring (Stage A, 9 wires)
ESP32 pins (USB-C at top) — left: 5V, G, 3.3, 4, 3, 2, 1, 0 · right: 5, 6, 7, 8, 9, 10, 20, 21.

| # | From | To | Wire |
|---|---|---|---|
| 1 | next to ESP32 3.3 | red + strip | M-M |
| 2 | next to ESP32 G | blue − strip | M-M |
| 3 | red + strip | OLED VCC | M-F |
| 4 | blue − strip | OLED GND | M-F |
| 5 | next to ESP32 8 | OLED SDA | M-F |
| 6 | next to ESP32 9 | OLED SCL | M-F |
| 7 | red + strip | TTP223 VCC | M-F |
| 8 | blue − strip | TTP223 GND | M-F |
| 9 | next to ESP32 3 | TTP223 I/O | M-F |

Then flash `firmware/bag_clip` (ESP32C3 Dev Module, USB CDC On Boot Enabled, Minimal SPIFFS, `BATT_FITTED 0`, and `OLED_TYPE OLED_SH1106` for the 1.3" screen): expect "Bag Clip v3.2.0" → "Set me up!".

## Open / next
1. User still finds the wiring confusing: last offer was a **simple flat top-down 2D drawing** (photo-like breadboard view, big labels) added to the guide. Ask which part is unclear (pin names, breadboard strips, or how wires plug in).
2. User to buy the missing parts and do the **one-hour app test** on the Pixel (song still shown after an hour locked).
3. ESP32 header pins soldered 3 Dec 2026 (screen lights up). Remaining: solder the OLED's 4-pin header, wire and test the touch pad, then pre-flight stages 3–5 in `PROJECT.md`.
