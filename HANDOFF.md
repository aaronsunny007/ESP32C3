# Handoff: where we left off (1 Dec 2026)

Paste this into a new chat (or say "read HANDOFF.md and PROJECT.md in aaronsunny007/esp32c3") to continue.
**Scope: the clip and its 128x64 one-colour OLED only.** No web pages unless the user asks for one.
**Never remove or delete anything (skills, files, features, branches, artifacts) without asking the user first.**

## State right now (read these three lines first)
- **Git:** everything through PR #10 is merged into the default branch `claude/project-thread-q67a4a`. **Nothing is pending** — don't go looking for a branch to merge.
- **Firmware version: 3.2.0** (`FW_VERSION` in `config.h`). The screen shows "Bag Clip v3.2.0" — that is a *successful* flash, not a stale one.
- **Hardware:** pre-flight stage 1 passed; the **1.3" SH1106** screen works on press-fitted wires (0x3C). The touch pad is **not wired** and nothing past the screen has ever run. **Blocked on buying a soldering iron** → no headers → no breadboard → no pad → stages 2-5.

## Project
ESP32-C3 "Now Playing" bag clip: a 128x64 OLED shows the song playing on the phone; tap pad = play/pause/skip. **v3 = Bluetooth only** + a small Android app (`phone-app/`). The Wi-Fi code and the browser settings page were removed on 1 Dec 2026 (v2 is in git history). Source of truth: `PROJECT.md`. Repo: `aaronsunny007/esp32c3`, default branch `claude/project-thread-q67a4a`.

The screen in hand is the **1.3" SH1106**, so build with `OLED_TYPE OLED_SH1106`. Its pin order is **VCC, GND, SCK, SDA** — *not* the same as the 0.96" boards. Always wire by the labels on your own board.

## Known defects (full list and reasoning in `docs/review-2026-12-01.md`)
A five-seat review on 1 Dec found ~60 issues. Fixed so far: the first-pairing race and the reconnect storm in `ClipLink.kt`, the stale-GATT callbacks, the boot battery false-sleep, `BATT_CRITICAL_MV`. **Still open and worth reading before bench work:** the now-playing payload can exceed one ATT write; status notifications go to any subscriber; `settings` is written from the BLE task with no lock. The review doc lists them in the order to tackle them, keyed to pre-flight stages.

**Safety, before any battery work:** a stock TP4056 module charges at ~1000 mA, which is 2.2C into the 450 mAh cell. Change R3 to 4.7 kOhm *before* the cell is ever connected. Solder the cell leads last, one at a time, and meter them first (3.6-4.0 V).

**Sound can't run on the buzzer in hand.** `sound.cpp` drives a *passive* piezo with LEDC tones; the buzzer bought on 29 Nov is **active** (one fixed tone). Everything under Menu → Sound, the tunes, and "Ring my clip" need a passive disc, or an active-buzzer mode adding to `sound.cpp`.

## Removed 1 Dec 2026 (on request, to cut the feature count)
The Wi-Fi half (`wifi_link`, `spotify`, `web_portal`, `art.cpp`, `certs.h`, `secrets.example.h`, the `WIFI_MODE` flag, the Wi-Fi BLE characteristic and the Wi-Fi network list in `settings.cpp`) and the browser settings page (`phone/index.html`). The music player, taps, album art and pairing are untouched: they all run over Bluetooth. What is gone is Wi-Fi OTA (flash over USB), the `bagclip.local` page and the no-app Spotify fallback. v2 is in git history. **Kept, on request:** the menu and every item in it, Sound, the music player screen, the feeding streak, album art, Next up, Ring my clip, the greeting, the idle animation and the `tools/` generators.

## Features built so far (all merged, PRs #1-#10)
- **Birthday greeting at switch-on** (PR #4): panda in its cap + "Hpy bday Kusuma." -> tap -> the paw takes the cap off -> "From your lovely panda" -> tap -> normal clip. Edit text/animation in `tools/make_oled_panda.py`; `GREETING_ENABLED` in `config.h`.
- **The menu and everything under it (merged in PRs #5-#10, builds green):**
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

**Status 29 Nov 2026:** stage 1 passed (Blink). User has the **1.3" SH1106** screen (pin order VCC, GND, SCK, SDA), so build with `OLED_TYPE OLED_SH1106` and order the **1.3" case**. The buzzer they bought is **active** (needs a passive one for tunes; or add an active-buzzer mode). No soldering iron yet: ESP32 header pins and OLED wires still to solder. Windows laptop: COM3–6 are Bluetooth, the ESP32 shows as COM7; Arduino IDE tends to auto-pick "ESP32 Family Device"/S3, so reselect ESP32C3 Dev Module.

**Still to buy (1 Dec, after the 29 Nov shop run):** **soldering iron kit** (the blocker — nothing else can proceed); 400-point breadboard; **M-F jumper wires** (only M-M and F-F were bought); **100 nF cap** (required, not optional — the battery reading is noisy without it); **passive piezo buzzer** (12 mm disc) + 100 Ω resistor for sound (GPIO 10); metal badge clip with strap; double-sided foam tape; Kapton/electrical tape and flux (if the kit has none); the 1.3" case print.

Already bought 29 Nov, don't re-buy: the 1.3" SH1106 OLED, jumper wires (M-M, F-F), 1N5819-type diodes, resistors (measure them — they only *look* like 100 kΩ), multimeter.

## Guides
- Panda case (`case/README.md`): two parts, white front + black back with ears, click together. The back STL also holds 3 small black face pieces (two droopy eye patches round the screen, pinned + glued; a nose in a pocket) so it looks like a panda; the user chose this simple look over the arms/tail/bamboo version. STLs for 0.96" and 1.3" in `case/stl/`; source `case/panda_case.scad` (OpenSCAD, fit checks built in). User has no 3D printer → online print service. Measure screen glass offset, battery, TP4056 before ordering. **Not ordered yet** (the user made an iamRapid quote, ₹366 incl. delivery for PETG white front / black back, but didn't order). Main parts arrived 29 Nov 2026. Pick 0.96" or 1.3" files to match the screen; the 1.3" screen is only needed for the 1.3" case.
- 3D build guide (private): https://claude.ai/artifact/6hmrLLUdS83oHmUgmjvU4m — A bench test, B final soldered wiring, C assembly; app install; soldering basics.
- Design skill: Impeccable v4.12.0 (pbakaus/impeccable) lives in `.claude/skills/impeccable` with 5 agents in `.claude/agents` and its hooks in `.claude/settings.json` (checks UI files after edits; engine binary downloads once into `~/.impeccable/bin/`). For the Android app and web pages, not the OLED. Update with `npx impeccable update`. `/impeccable init` not run yet.
- Other repo skills: `.claude/skills/3d-printing` (TrillyD13/3d-printing-skill: STL checks, print prep; don't start its `server/`, it runs code unsandboxed) and `.claude/skills/design-taste-frontend` (tasteskill 2.5.1, web pages; 40 MB with stock photos). `.claude/settings.json` also enables Anthropic's plugins from the `anthropics/skills` marketplace: document-skills (Word/Excel/PowerPoint/PDF), example-skills, claude-api, academy-guide, discernment-nudge (adds follow-up questions to long answers; disable it there if unwanted).
- UI/UX Pro Max v2.15.0 (nextlevelbuilder/ui-ux-pro-max-skill), enabled as a plugin in `.claude/settings.json`: 7 skills (ui-ux-pro-max: styles, palettes, fonts, UX rules incl. Jetpack Compose; design-system, ui-styling, design, brand, banner-design, slides). Its logo/icon generators need a Gemini API key (none set); fetch-background downloads Pexels photos.
- Bencium marketplace (bencium/bencium-marketplace), 18 plugins enabled in `.claude/settings.json`: design (controlled/innovative/impact UX designer, design-audit, design-qe, typography, relationship-design), thinking (negentropy-lens, renaissance-architecture, human-architect-mindset, vanity-engineering-review), adaptive-communication (adapts reply style), bencium-code-conventions, bencium-aeo, insurgent-campaign, hungarian-humanizer, eu-ai-act-reviewer, bencium-loop (9 `/bencium-*` commands; its hooks stay silent unless `.harness/` exists). Not installed: bencium-harness (deprecated alias of bencium-loop) and emotion-statusline (calls Haiku every turn; status line not shown in the cloud app): ask the user.
- Vercel skills (vercel-labs/agent-skills, pinned in `skills-lock.json`, update with `npx skills update -p`): web-design-guidelines (UI/accessibility review), writing-guidelines, vercel-react-best-practices, vercel-react-native-skills, vercel-composition-patterns, vercel-react-view-transitions, deploy-to-vercel, vercel-cli-with-tokens, vercel-optimize. The project has no React or Vercel site, so only the two guideline reviews apply today.
- App install: Chrome on Pixel, sign in to GitHub → Actions → latest green "Build firmware and app" → artifact **bag-clip-app** → Files → Extract → install `app-debug.apk` → Settings → Apps → Bag Clip → ⋮ → Allow restricted settings → in app: Allow Bluetooth, Allow reading what's playing (skip Find my clip for now).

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
2. **Buy the soldering iron.** It is the single blocker: no iron → no headers → no breadboard → no pad → pre-flight stages 2-5 all stay shut. Buy it on its own, before the rest of the list.
3. The **one-hour app test** on the Pixel (song still shown after an hour locked) — this needs no clip and no iron, so it can run in parallel.
4. Then, in this order: solder the ESP32 headers and the 4 OLED wires → breadboard + M-F jumpers → TTP223 on GPIO 3 (stage 2) → install the APK and pair (stage 3, the real moment of truth) → battery with R3 changed first (stage 5) → measure → only then order the case print.
