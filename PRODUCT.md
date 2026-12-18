# Product

<!-- impeccable:product-schema 1 -->

## Platform

android

## Stack
React Native (Expo SDK 58, TypeScript, expo-router) for the screens, in `phone-app-rn/`. The Bluetooth link, the music listener and album-art dithering stay native Kotlin (`phone-app-rn/modules/clip-engine/`), because only native code keeps working with the phone locked and the app closed. Chosen by the user (a React developer, so they can edit the screens).

## Users
- **Kusuma**: the clip is a birthday gift to her. She carries it on her bag and uses the app day to day: setting it up once, seeing that it's connected, finding the clip, changing brightness or sound. She is not technical.
- **The maker (Aaron)**: builds, flashes and tunes the clip and needs the technical details: firmware version, battery voltage, connection state and the clip's Bluetooth address.

## Product Purpose
"My petPanda" is the phone companion for the Bag Clip, an ESP32-C3 wearable with a 128×64 one-colour OLED (0.96" SSD1306 or 1.3" SH1106) that shows the song playing on the phone. A touch pad on the clip does play/pause/skip. The app reads what any music app is playing (Spotify, YT Music and others) and sends it, with a 32×32 dithered cover, to the clip over Bluetooth LE. It then turns taps on the clip into play, pause and skip on the phone. It is a success when the song stays on the clip all day without anyone opening the app.

## Positioning
A personal, handmade gift with a character: the panda that lives on the clip's screen (idle animation, moods, feeding, the birthday greeting). The app belongs to that panda; it is not a generic device-settings utility.

## Operating Context
- The phone is the user's Google Pixel, stock Android 13 or newer. The app is sideloaded from a GitHub Actions artifact and isn't on the Play Store.
- The app is opened rarely: once for setup, then to ring a lost clip, change a setting or check the battery. Most of its work happens in the background.
- Setup needs four things:
  - Bluetooth permission;
  - "Notification access", which sideloaded apps on Android 13+ only get after "Allow restricted settings" in App info;
  - pairing with the 6-digit PIN that the clip shows;
  - optionally, an unrestricted battery setting.
- The clip sleeps after a few idle minutes. A tap wakes it, and the app reconnects by itself.

## Capabilities and Constraints
- **Bluetooth protocol:** see `PROJECT.md`, "Bluetooth protocol". Characteristics: settings, control (including `ring`/`ringstop`), status (fw, bat, mv, usb), now playing, album art and buttons.
- **Clip settings:** brightness 1–255, dim 0–3600 s, sleep 0–240 min, scroll speed 1–5, album art on/off, and sound Off/Low/High (only sent when the clip reports `sound=`).
- **Ring my clip:** a loud 20 s tune on the clip, which a tap on the clip stops. It only works while the clip is awake and connected.
- **Clip display:** it only has plain ASCII text, so the app turns accents into plain letters and other scripts into "?".
- **Fixed for updates:** package `com.bagclip.app`, signing key `bagclip-debug.keystore` and service `com.bagclip.app.MediaListener` must stay the same, so updates install over the old app.
- **No iPhone version:** iOS doesn't let apps read what other apps play.
- **Clip battery:** reads `bat=-1` until the battery divider resistors are fitted (`BATT_FITTED 0`).

## Brand Commitments
- Launcher name: **My petPanda**. The clip's Bluetooth name stays `BagClip`.
- The panda is the character in the app too, and it is the same panda as on the clip: the firmware's own bitmaps (`firmware/bag_clip/panda_anim.h`, `music_img.h`, `mood_img.h`) are the source.
- The physical case is a panda, with a white front and a black back with ears.

## Evidence on Hand
- The firmware's OLED bitmaps and the Adafruit GFX 5×7 font, which give an exact preview of the clip's screen.
- Screen renders from the firmware simulator.
- There are no photos of the finished clip yet, and no testimonials. Don't invent any.

## Product Principles
1. The clip is the star; the app gets out of the way once it's set up.
2. Warm for Kusuma, precise for the maker: friendly words by default, details one tap away.
3. Show the real clip: previews and pandas come from the firmware, not lookalikes.
4. Never strand the user in setup: every step says what Android will show next and how to get back.

## Accessibility & Inclusion
Follows the phone's light/dark setting and system font size. Touch targets are at least 48 dp. Text contrast meets WCAG AA in both themes.
