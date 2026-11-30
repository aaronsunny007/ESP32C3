---
version: 1
slug: "phone-app-rn"
primary_target: "phone-app-rn"
related_targets: []
---

## Scope
The "My petPanda" Android app (phone-app-rn): setup flow, Clip (home), Settings, About. Mode: Operate. Users: Kusuma (daily, non-technical) and the maker (details).

## Direction contract
THESIS: The app is the bag the panda clip hangs on. It should look like a hand block-printed cotton tote, a jhola, not a gadget settings utility. The category default it refuses is a grey device dashboard with a blue accent and a battery gauge.

OWN-WORLD: Block-print cotton.
- Light theme: undyed kora cotton ground. Dark theme: indigo dabu-dyed cloth.
- Inks: iron-black (never pure black), indigo for the primary colour and the app bar, madder red for ringing and destructive actions, turmeric for charging and warnings, bamboo green for "connected".
- The pixel panda from the firmware is printed as a carved block: each lit pixel is a small inked square.
- A bamboo-leaf block repeat runs as a border under the app bar.
- Type: Baloo 2 (Ek Type) for headings; Roboto for body text and controls.
- Controls are stock Material 3.

STORY:
- Kusuma opens the app and sees her clip exactly as it looks right now, and that it's connected.
- She can ring it, or change brightness and sound.
- The maker finds firmware, voltage and the Bluetooth address under About.

FIRST VIEWPORT (Clip tab):
- An indigo top app bar with "My petPanda" and the bamboo border.
- A status chip ("Connected" in green, or "Asleep", "Pairing…").
- The hero: the panda case drawn in SVG (white front, black ears) around a live 128×64 OLED preview, at about 80% of the width.
- Below it: the phone's song and app name, then one row with the clip's battery and firmware.
- An extended FAB, "Ring my clip", bottom right.
- A Material navigation bar: Clip · Settings · About.

FORM: Hand block-printed cotton tote (jhola), grounded candidate 7 of 7. seed:bbb467e5ffc67392.

Raises from the dealt challengers:
- **Kept from the split-flap board:** state changes restyle elements in place and never shift the layout. The preview's text stays on the clip's 6 px character cells.
- **Kept from centre-rail setting:** states are printed marks. On is a filled stamp, off is an outlined stamp, and disabled is struck through.
- **Kept from the streaming wall:** while the clip rings, everything except the preview and the Stop button dims.
- **Kept from the transit diagram:** setup progress is a running-stitch line with knots at the stations. The current station shows the steps on both sides of it.

Signature move: the block press. When the clip connects (and on setup steps), the pixel panda stamps onto the cloth: it scales from 1.06 to 1 and its ink settles. A second ink layer is offset by 1 px for mis-registration, then settles into place. Remove-animations gets an instant cut.

FINISH: unreviewed and undocumented is unfinished; this build ends with the finish review, the verdict, DESIGN.md, and every shipping raster carrying its provenance

## Constraints
- Native platform (Android 13+ Pixel). Screenshots here come from the react-native-web build because the container has no emulator; say so in reviews.
- Package, signing key and MediaListener class stay the same.
- Clip text is ASCII; the phone's own text is shown in full Unicode in the app.
