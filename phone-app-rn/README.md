# My petPanda: the Bag Clip app (React Native)

The phone app for the Bag Clip, rebuilt in React Native (Expo SDK 58). It replaces
`../phone-app/` (Kotlin) once it has been tested on the phone. It uses the same package
name and signing key, so it installs over the old app and keeps the pairing and
"Notification access".

## What's where

| Path | What it is |
|---|---|
| `src/app/` | Screens (Expo Router): `setup.tsx` (first run), `(tabs)/clip.tsx`, `settings.tsx`, `about.tsx` |
| `src/ui/` | Components: the clip preview in its panda case, the printed panda stamp, Material controls |
| `src/oled/` | A pixel-exact port of the firmware's screens (`firmware/bag_clip/ui.cpp`) and its 5×7 font |
| `src/clip/` | The clip's text formats (settings, status), the app state hook, the preview state |
| `src/engine/` | `index.ts` talks to the native engine; `index.web.ts` is a demo engine for the browser |
| `modules/clip-engine/` | The native engine (Kotlin): Bluetooth link, music listener, art dithering, scanner |
| `plugins/withBagClip.js` | Signs every build with `bagclip-debug.keystore` |
| `src/theme.ts` | Colours (light: kora cotton, dark: indigo cloth) and the type scale |
| `../.impeccable/surfaces/phone-app-rn.md` | The design direction ("hand block-printed cotton bag") |

The Bluetooth and music code stays native on purpose: Android starts the music listener
by itself and keeps it running with the phone locked, without loading any JavaScript.
The screens only show the engine's state and send it commands.

## Edit the screens in a browser

```bash
npm install
npx expo start --web
```

The web build uses the demo engine, with sample song data and no Bluetooth. Pick a state
with `?demo=connected` (the default), `nothing`, `asleep`, `pairing`, `setup`,
`setup-music` or `setup-find`. Then go to `/clip`, `/settings`, `/about` or `/setup`.

## Checks

```bash
npx tsc --noEmit
npx jest
```

`src/oled/__tests__` compares the preview with the firmware's real drawing code. Its
`.pbm` fixtures were rendered from `firmware/bag_clip/ui.cpp` (see
`fixtures/firmware_sim_main.cpp`). Regenerate them when the clip's screen layout
changes, and port the change to `src/oled/screens.ts`.

If you change the panda pictures in the firmware, run these again:

```bash
node scripts/gen-oled-assets.mjs
python3 scripts/make-icons.py
```

## Build the APK

GitHub Actions builds it on every push: job `android-app-rn`, artifact
**my-petpanda-app** (`app-release.apk`). It is also published as a plain .apk, so on the
phone (signed in to GitHub) just tap
https://github.com/aaronsunny007/ESP32C3/releases/download/app-latest/my-petpanda.apk
(arm64 only, about 34 MB, which covers every recent phone). To build it locally you need
the Android SDK and NDK:

```bash
npx expo prebuild -p android --clean
cd android && ./gradlew assembleRelease
```
