---
name: My petPanda
description: The phone app for the panda bag clip, printed like a hand block-printed cotton jhola.
colors:
  background: "#E8E3D8"
  surface: "#F3F0E8"
  surface-container: "#DDD7CA"
  surface-high: "#D1CABB"
  on-surface: "#1E1B22"
  on-surface-variant: "#4A4650"
  outline: "#77737D"
  outline-variant: "#C4BEB1"
  primary: "#233C7A"
  on-primary: "#F4F2EC"
  primary-container: "#D9DFF2"
  on-primary-container: "#14244D"
  bar: "#233C7A"
  on-bar: "#F4F2EC"
  bar-print: "#E3E6EE"
  connected: "#2F6B3F"
  connected-container: "#D3E8D5"
  on-connected-container: "#123A1E"
  madder: "#A8322A"
  madder-container: "#F6D9D4"
  on-madder-container: "#4E100B"
  turmeric: "#8A5A00"
  turmeric-container: "#F7E3B5"
  on-turmeric-container: "#3A2600"
  stamp-ink: "#1E1B22"
  stamp-offset: "#A8322A"
  scrim: "rgba(17, 14, 22, 0.62)"
  case-front: "#FBFBF8"
  case-front-edge: "#D6D4CC"
  case-back: "#17151B"
  case-rim: "#17151B"
  oled-glass: "#07080B"
  oled-pixel: "#EAF1FF"
  dark-background: "#16234D"
  dark-surface: "#1C2B5C"
  dark-surface-container: "#233468"
  dark-surface-high: "#2C3F7A"
  dark-on-surface: "#EEEAE0"
  dark-on-surface-variant: "#C5C8DC"
  dark-outline: "#8E95B8"
  dark-outline-variant: "#3E5090"
  dark-primary: "#BCCBF7"
  dark-on-primary: "#14244D"
  dark-primary-container: "#3654A6"
  dark-on-primary-container: "#E3E9FC"
  dark-bar-print: "#D8DCE8"
  dark-connected: "#8FD19E"
  dark-connected-container: "#1F4A2C"
  dark-on-connected-container: "#CFEFD5"
  dark-madder: "#FFB4A8"
  dark-madder-container: "#7A221B"
  dark-on-madder-container: "#FFDAD4"
  dark-turmeric: "#F2C35B"
  dark-turmeric-container: "#5A3D00"
  dark-on-turmeric-container: "#FFE5B0"
  dark-stamp-ink: "#ECE9E1"
  dark-stamp-offset: "#6F8BDB"
  dark-scrim: "rgba(5, 9, 24, 0.7)"
  dark-case-front: "#F3F2EE"
  dark-case-front-edge: "#BDBBB4"
  dark-case-back: "#05070D"
  dark-case-rim: "#8E95B8"
  dark-oled-glass: "#030406"
typography:
  app-bar-title:
    fontFamily: "Baloo 2, Roboto, sans-serif"
    fontSize: "24px"
    fontWeight: 700
    lineHeight: "32px"
  headline-medium:
    fontFamily: "Baloo 2, Roboto, sans-serif"
    fontSize: "28px"
    fontWeight: 700
    lineHeight: "36px"
  headline-small:
    fontFamily: "Baloo 2, Roboto, sans-serif"
    fontSize: "24px"
    fontWeight: 700
    lineHeight: "32px"
  title-large:
    fontFamily: "Baloo 2, Roboto, sans-serif"
    fontSize: "22px"
    fontWeight: 700
    lineHeight: "28px"
  title-medium:
    fontFamily: "Roboto, sans-serif"
    fontSize: "16px"
    fontWeight: 500
    lineHeight: "24px"
    letterSpacing: "0.15px"
  title-small:
    fontFamily: "Roboto, sans-serif"
    fontSize: "14px"
    fontWeight: 500
    lineHeight: "20px"
    letterSpacing: "0.1px"
  body-large:
    fontFamily: "Roboto, sans-serif"
    fontSize: "16px"
    fontWeight: 400
    lineHeight: "24px"
    letterSpacing: "0.15px"
  body-medium:
    fontFamily: "Roboto, sans-serif"
    fontSize: "14px"
    fontWeight: 400
    lineHeight: "20px"
    letterSpacing: "0.25px"
  body-small:
    fontFamily: "Roboto, sans-serif"
    fontSize: "12px"
    fontWeight: 400
    lineHeight: "16px"
    letterSpacing: "0.4px"
  label-large:
    fontFamily: "Roboto, sans-serif"
    fontSize: "14px"
    fontWeight: 500
    lineHeight: "20px"
    letterSpacing: "0.1px"
  label-medium:
    fontFamily: "Roboto, sans-serif"
    fontSize: "12px"
    fontWeight: 500
    lineHeight: "16px"
    letterSpacing: "0.5px"
rounded:
  sm: "8px"
  md: "12px"
  lg: "16px"
  xl: "28px"
  full: "999px"
spacing:
  sm: "8px"
  md: "12px"
  lg: "16px"
  xl: "24px"
components:
  app-bar:
    backgroundColor: "{colors.bar}"
    textColor: "{colors.on-bar}"
    typography: "{typography.app-bar-title}"
    height: "64px"
    padding: "0 16px"
  button-filled:
    backgroundColor: "{colors.primary}"
    textColor: "{colors.on-primary}"
    typography: "{typography.label-large}"
    rounded: "{rounded.full}"
    height: "48px"
    padding: "0 24px"
  button-tonal:
    backgroundColor: "{colors.primary-container}"
    textColor: "{colors.on-primary-container}"
    typography: "{typography.label-large}"
    rounded: "{rounded.full}"
    height: "48px"
    padding: "0 24px"
  button-outlined:
    textColor: "{colors.primary}"
    typography: "{typography.label-large}"
    rounded: "{rounded.full}"
    height: "48px"
    padding: "0 24px"
  button-text:
    textColor: "{colors.primary}"
    typography: "{typography.label-large}"
    rounded: "{rounded.full}"
    height: "48px"
    padding: "0 12px"
  button-danger:
    textColor: "{colors.madder}"
    typography: "{typography.label-large}"
    rounded: "{rounded.full}"
    height: "48px"
    padding: "0 24px"
  button-disabled:
    textColor: "{colors.on-surface-variant}"
    typography: "{typography.label-large}"
    rounded: "{rounded.full}"
    height: "48px"
    padding: "0 24px"
  fab:
    backgroundColor: "{colors.primary-container}"
    textColor: "{colors.on-primary-container}"
    typography: "{typography.label-large}"
    rounded: "{rounded.lg}"
    height: "56px"
    padding: "0 20px"
  fab-ringing:
    backgroundColor: "{colors.madder-container}"
    textColor: "{colors.on-madder-container}"
    rounded: "{rounded.lg}"
    height: "56px"
  fab-struck:
    backgroundColor: "{colors.surface-container}"
    textColor: "{colors.on-surface-variant}"
    rounded: "{rounded.lg}"
    height: "56px"
  chip-status-connected:
    backgroundColor: "{colors.connected-container}"
    textColor: "{colors.on-connected-container}"
    typography: "{typography.label-large}"
    rounded: "{rounded.sm}"
    height: "32px"
    padding: "0 12px"
  chip-status-idle:
    backgroundColor: "{colors.surface-container}"
    textColor: "{colors.on-surface-variant}"
    rounded: "{rounded.sm}"
    height: "32px"
    padding: "0 12px"
  chip-filter:
    textColor: "{colors.on-surface-variant}"
    typography: "{typography.label-large}"
    rounded: "{rounded.sm}"
    height: "32px"
    padding: "0 14px"
  chip-filter-selected:
    backgroundColor: "{colors.primary-container}"
    textColor: "{colors.on-primary-container}"
    rounded: "{rounded.sm}"
    height: "32px"
    padding: "0 14px"
  segmented-button:
    textColor: "{colors.on-surface}"
    typography: "{typography.label-large}"
    rounded: "{rounded.full}"
    height: "48px"
  segmented-button-selected:
    backgroundColor: "{colors.primary-container}"
    textColor: "{colors.on-primary-container}"
  list-item:
    textColor: "{colors.on-surface}"
    typography: "{typography.body-large}"
    height: "56px"
    padding: "8px 16px"
  navigation-bar:
    backgroundColor: "{colors.surface}"
    textColor: "{colors.on-surface-variant}"
  navigation-indicator:
    backgroundColor: "{colors.primary-container}"
    textColor: "{colors.on-primary-container}"
  snackbar:
    backgroundColor: "{colors.on-surface}"
    textColor: "{colors.surface}"
    typography: "{typography.body-medium}"
    rounded: "{rounded.sm}"
    height: "48px"
    padding: "14px 16px"
  dialog:
    backgroundColor: "{colors.surface}"
    textColor: "{colors.on-surface}"
    rounded: "{rounded.xl}"
    padding: "24px"
    width: "400px"
  help-note:
    backgroundColor: "{colors.surface-container}"
    textColor: "{colors.on-surface-variant}"
    rounded: "{rounded.lg}"
    padding: "16px"
---

# Design System: My petPanda

## Overview

**Creative North Star: "The Block-Printed Jhola"**

The app is the bag the panda clip hangs on. Every screen is a length of hand block-printed cotton: undyed kora cotton in the light theme, indigo dabu-dyed cloth in the dark theme, printed in a small set of vegetable inks. The cloth is quiet and flat; the marks on it are what carry meaning. A connected clip is a green ink, a ringing clip is madder, a charging or warning state is turmeric, and everything structural is indigo. The world refuses the grey device dashboard with a blue accent and a battery gauge.

Under the cloth sit stock Material 3 controls on Android: a top app bar, filled, tonal, outlined and text buttons, an extended FAB, segmented buttons, filter chips, a switch, a slider, list rows, a navigation bar, snackbars and dialogs. The world does not replace them; it re-inks them. Three signature devices are what make it this world and not a re-coloured Material app: the bamboo-leaf block repeat along the app bar's hem, the pixel panda printed as a carved block that presses onto the cloth with a mis-registered second ink, and the panda case drawn around a live, pixel-exact copy of the clip's OLED. States read as printed marks: on is a filled stamp, off is an outlined stamp, disabled is struck through.

Density is low and the clip is the star: one hero per screen, one primary action, and state changes restyle elements in place rather than moving the layout.

**Key Characteristics:**
- Two cloths, one ink set: kora cotton (light) and indigo dabu (dark), both with an indigo app bar.
- Inks carry meaning: indigo structure, bamboo green connected, madder ringing and destructive, turmeric charging and warning.
- Material 3 controls, re-inked, never re-invented.
- States as printed marks: filled, outlined, struck through.
- The panda is always the firmware's own bitmap, never a lookalike.
- Flat tonal surfaces; the only shadows are Material's own on the FAB and snackbar.

## Colors

Natural cloth grounds printed in iron-black, indigo, madder, turmeric and bamboo green; every color is requested by job (a Material 3 role or a named ink), never by hex, and each role has a light-theme and a dark-theme value.

### Primary
- **Indigo Ink** (primary; light `primary`, dark `dark-primary`): the structural ink. Filled buttons, the switch and slider tracks, section headers, the stitch line and its knots in setup. In the dark theme it lifts to a pale washed indigo so it reads on indigo cloth.
- **Indigo Wash** (primary-container / on-primary-container): the tonal fill for the extended FAB at rest, the selected segment, the selected filter chip, tonal buttons and the navigation bar's active indicator.
- **Bag Indigo** (bar / on-bar): the app bar band. It is the same deep indigo in both themes; the cloth changes around it, the bag's band does not. The status bar text is light in both themes because of it.
- **Resist White** (bar-print): the undyed cloth showing through the bamboo-leaf border on the bar.

### Secondary
- **Bamboo Green** (connected, with connected-container / on-connected-container): the one "it's working" ink. The Connected status chip and its filled dot, and nothing else.
- **Madder Red** (madder, with madder-container / on-madder-container): ringing and destructive. The FAB while the clip rings ("Stop ringing"), danger buttons, danger list rows, the problem chip tone. In the light theme it is also the panda stamp's offset ink.

### Tertiary
- **Turmeric** (turmeric, with turmeric-container / on-turmeric-container): charging and attention. The attention tone of the status chip.

### Neutral
- **Kora Cotton** (background): the light theme's ground; every screen sits on it.
- **Pressed Kora** (surface): the navigation bar, dialogs, the snackbar's text colour in light.
- **Fold Shadow** (surface-container, surface-high): help notes, the struck FAB, pressed list rows, the switch's off track.
- **Iron-Black** (on-surface): body text and the panda stamp's ink in light. It is a warm violet-black, never #000.
- **Faded Iron** (on-surface-variant): secondary text, icons in list rows, the strike line on disabled controls.
- **Thread** (outline, outline-variant): outlined buttons, filter chips, segmented borders, the unsewn stitch and its knots, disabled borders.
- **Indigo Dabu** (dark-background and the dark surface family): the dark theme's cloth, deepening from background to surface-high in small tonal steps.
- **The Clip** (case-front, case-front-edge, case-back, case-rim, oled-glass, oled-pixel): the physical panda case and its screen, drawn as they are. White front plate, black back with ears, a near-black glass and a cool white pixel. In dark the rim lifts to the outline grey so the black ears still read on indigo.

### Named Rules
**The Ink Means Something Rule.** Green, madder and turmeric are state inks, not decoration. Green appears only when the clip is connected; madder only for ringing or for something that cannot be undone; turmeric only for charging or attention. The one exception is the panda stamp's offset block, which is a second printing ink, not a state.

**The No Pure Black Rule.** Text and stamp ink are iron-black (on-surface). Pure black exists only inside the drawn clip (case-back, oled-glass), because the clip is black.

**The Bag Band Rule.** The app bar is Bag Indigo in both themes. Never theme it to the cloth.

## Typography

**Display Font:** Baloo 2 (Ek Type), Bold, bundled as a TTF (with Roboto as fallback)
**Body Font:** Roboto (Android system)

**Character:** Baloo 2 is round, warm and Indian-made, a heading face that sits naturally next to block prints; Roboto keeps controls and running text stock Material and fully legible at the system font size.

### Hierarchy
- **App bar title** (Baloo 2 Bold, 24/32): the screen title on the indigo band.
- **Headline Medium** (Baloo 2 Bold, 28/36): the setup step heading, centred.
- **Headline Small** (Baloo 2 Bold, 24/32): dialog titles.
- **Title Large** (Baloo 2 Bold, 22/28): the caption beside the panda stamp on the Clip tab (song title, or the state in plain words).
- **Title Medium** (Roboto 500, 16/24): setting names.
- **Title Small** (Roboto 500, 14/20): section headers in the primary ink ("On the clip").
- **Body Large / Medium / Small** (Roboto 400, 16/24, 14/20, 12/16): list titles, captions and details, help lines under settings.
- **Label Large** (Roboto 500, 14/20, +0.1): every button, chip and segment label, and the current station under the stitch.
- **Label Medium** (Roboto 500, 12/16, +0.5): the neighbouring stations under the stitch.

### Named Rules
**The Baloo Stops At Titles Rule.** Baloo 2 is used for title-large and up only. Every control, label and line of body text is Roboto, so Material controls stay Material.

**The Clip Speaks Its Own Font Rule.** Text inside the OLED preview is the firmware's 5x7 GFX font on 6 px cells, ASCII only. The app's own text around it shows the phone's full Unicode.

## Layout

A single portrait column with a 16 dp side gutter (spacing lg) on the tabs and 24 dp (xl) in setup, where the body is centred and capped at 420 dp. Spacing steps are 8, 12, 16 and 24 dp; 16 dp is the default gap between blocks, and list rows use 16 dp horizontal padding.

The Clip tab: indigo app bar with the bamboo hem, the status chip at top left, the drawn clip centred at 86% of the content width (capped at 400 dp), then the 64 dp panda stamp beside the caption, then a facts row (battery, firmware) indented 80 dp to align with the caption text. The extended FAB floats 16 dp from the bottom right, and content scrolls with 120 dp bottom padding so it clears the FAB. A three-tab Material navigation bar (Clip, Settings, About) is always labelled.

Settings and About are full-width list layouts: section headers, then fields (16 dp horizontal, 12 dp vertical, 8 dp internal gap) and list rows. Setup puts the stitch progress at the top, centred and at most 360 dp wide.

**The Nothing Moves Rule.** A state change restyles elements in place (chip ink, FAB tone, strike line, the caption's words) and never shifts the layout.

**The Ringing Dims The Room Rule.** While the clip rings, everything except the drawn clip and the Stop button fades to 28% opacity over 240 ms.

## Elevation & Depth

Flat by default. Depth comes from tonal steps of the cloth (background, surface, surface-container, surface-high), not from shadows. The only shadows are Material's own: the extended FAB at elevation 3 and the snackbar at elevation 6. A struck FAB loses its shadow, so an unavailable action sits flat on the cloth. Dialogs sit on a dark scrim (62% iron-black in light, 70% deep indigo in dark).

### Shadow Vocabulary
- **FAB** (Android elevation 3; iOS/web `0 2px 6px` at 18% of on-surface): the one floating action.
- **Snackbar** (Android elevation 6): transient feedback above the FAB.

### Named Rules
**The Flat Cloth Rule.** Cards, notes, chips and lists have no shadow. If something needs to stand apart, step it one tonal surface up.

## Shapes

Material 3 corners: pill (full) for buttons and segmented groups, 16 dp for the FAB and help notes, 8 dp for chips and the snackbar, 12 dp for inline notes in Settings, 28 dp for dialogs. Borders are 1 dp thread lines.

The pixel shapes are the world's own: a panda stamp pixel is a square at 86% of its cell with a hair of cloth between neighbours, and the OLED preview's rows have a 12% dark line between them like the real panel's grid. The drawn clip has the case's own geometry: ear circles behind a 44 px-corner black back, a 38 px-corner white front, droopy eye patches either side of the screen and a small nose below it.

**The Strike Rule.** A disabled or unavailable control keeps its shape and gets a 1.5 dp horizontal line through its middle in its text colour, inset 10 dp from each side. It is a cancelled mark on the cloth, not a grey ghost.

## Components

### Buttons
Stock Material 3 buttons, re-inked.
- **Shape:** full pill, 48 dp minimum height, 24 dp horizontal padding (12 dp for text buttons), 1 dp border on every kind.
- **Filled:** Indigo Ink fill, on-primary label. **Tonal:** Indigo Wash with on-primary-container, used for the one recovery action under the Clip caption ("Turn on Bluetooth", "Pair again").
- **Outlined:** transparent with a thread outline and primary label. **Text:** no border, primary label; dialog Cancel.
- **Danger:** outlined with a madder label; used for destructive confirms.
- **Pressed:** Android ripple (12% iron-black in light, 16% white in dark) plus 88% opacity.
- **Disabled:** transparent with an outline-variant border, faded label, and struck through. **Busy:** a small activity indicator replaces the icon.

### Extended FAB
The screen's one primary action, "Ring my clip", bottom right.
- **Shape:** 16 dp corners, 56 dp high, 20 dp horizontal padding, 24 dp icon, 12 dp gap.
- **Rest:** Indigo Wash. **Ringing:** madder-container with on-madder-container, label "Stop ringing", bell-off icon. **Struck** (clip not connected): surface-container, faded label, strike line, no shadow; it still answers a tap with a snackbar explaining why.

### Chips
- **Status chip:** 8 dp corners, 32 dp high, a 10 dp dot and a label-large word. Connected is the only tone with a filled dot (bamboo green); every other tone (attention, problem, busy, idle) has a ring dot in its ink on its container.
- **Filter chips:** 8 dp corners, 32 dp high with 8 dp vertical hit slop. Unselected is an outline; selected is Indigo Wash with a check icon. Disabled chips are struck through.

### Segmented Buttons
A pill-shaped group with a 1 dp outline, 48 dp high, segments split by 1 dp thread lines. The selected segment fills with Indigo Wash and gains a check icon. Disabled: outline-variant border and every segment struck through.

### Inputs (Switch, Slider)
Stock Android controls. The switch track is Indigo Ink when on and surface-high when off; the thumb is on-primary when on and outline when off. The slider runs Indigo Ink to the thumb and outline-variant after it.

### Lists
Rows at least 56 dp high with 16 dp horizontal padding and a 16 dp gap: a 24 dp leading icon in faded iron, body-large title, body-medium detail. Pressed rows tint to surface-container. Danger rows ink both icon and title in madder. Section headers are title-small in primary.

### Navigation
- **Top app bar:** Bag Indigo, the title in Baloo 2 Bold 24 dp on light cloth colour, 64 dp minimum below the status bar, then the bamboo border.
- **Navigation bar:** native Material bottom tabs on surface, always labelled. Active indicator Indigo Wash; active icon on-primary-container; inactive icons and labels faded iron.

### Feedback
- **Snackbar:** inverse (on-surface ground, surface text), 8 dp corners, 16 dp from the sides, above the FAB; fades up in 220 ms and down in 160 ms; dismisses after 4 s; announced politely.
- **Dialog:** surface, 28 dp corners, 24 dp padding and gap 16, at most 400 dp wide; headline-small title, body-medium text, actions right-aligned (text Cancel, then filled or danger confirm).

### Bamboo Border (signature)
A 22 dp-high resist-print repeat under the app bar, tiled every 34 dp: a cane segment with a node gap, a pair of leaves rising off the node, and a dot between, in Resist White on Bag Indigo. It is decorative and hidden from accessibility.

### Panda Stamp (signature)
The firmware's own 64x64 panda bitmaps (idle frames and the happy and sleep moods) printed as a carved block: each inked pixel a small square. On light cloth the panda's dark parts and outline are inked and the fur is bare cloth; on indigo cloth the fur itself is printed in pale ink, as the OLED draws it. A second block in the offset ink (madder in light, washed indigo in dark) sits a fraction off register.

**The Block Press.** When the clip's state changes and on each setup step, the stamp presses: the ink scales from 1.06 to 1 and its opacity rises from 0.35 to 1, while the offset block lands 2 px off and settles to about 0.7 px, over 520 ms with an exponential ease-out. With reduced motion it is an instant cut.

### Clip Preview (signature)
The panda case drawn in SVG (white front, black back with ears, eye patches, nose) around a live 128x64 OLED copy scaled 1.75x, redrawn at about 15 fps while visible. The case inks follow the theme; **the screen content does not**. It is a pixel-exact port of the firmware's `ui.cpp` and always renders cool white pixels on black glass. It is exposed as one image with a spoken description of what the clip shows.

### Stitch Progress (signature)
Setup progress as a running stitch: dashed 2.5 dp lines (6 on, 5 off) between knots. Done knots are filled indigo dots, the current knot a larger indigo ring, the rest small thread rings. Under it, the current station is named in label-large primary, with the neighbouring stations either side in label-medium.

## Do's and Don'ts

### Do:
- **Do** ask the theme for a role or a named ink (`primary`, `connected`, `madder`), never a hex.
- **Do** keep the app bar Bag Indigo (#233C7A) in both themes with the bamboo border under it.
- **Do** strike through disabled and unavailable controls (1.5 dp line, inset 10 dp) instead of only fading them.
- **Do** use the firmware's own bitmaps for every panda; print them with the carved-block pixel squares.
- **Do** keep one primary action per screen, as an extended FAB on the Clip tab.
- **Do** keep touch targets at least 48 dp (use hit slop on 32 dp chips) and keep AA contrast in both cloths.
- **Do** give every press-style motion a reduced-motion instant cut.

### Don't:
- **Don't** use pure black (#000) for text or ink; use iron-black (#1E1B22).
- **Don't** use bamboo green for anything but "connected", or madder for anything but ringing, destructive actions and the panda stamp's offset block.
- **Don't** theme, recolour or restyle the OLED preview's content; it mirrors the clip pixel for pixel.
- **Don't** set controls or body text in Baloo 2; it is for titles only.
- **Don't** add shadows to cards, notes or chips; step up a tonal surface instead.
- **Don't** move the layout when state changes; restyle in place.
- **Don't** draw a lookalike panda or a generic device icon where the real clip or panda belongs.
