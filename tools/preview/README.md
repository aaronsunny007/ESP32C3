# Screen preview (no hardware needed)

Builds the clip's **real** drawing code (`firmware/bag_clip/ui.cpp` plus Adafruit-GFX) as a
little PC program and draws every screen into a PNG, so a layout can be checked before
flashing anything — or before the hardware even arrives.

```bash
cd tools/preview
./build.sh                       # needs g++ and Adafruit-GFX installed
./preview | python3 to_png.py out/
```

You get `out/<screen>.png` (128×64 blown up 4×, white on black like the real OLED) and
`out/contact-sheet.png` with all of them on one page. A copy of the sheet lives in
`docs/images/screens_preview.png`.

## What is real and what is faked

Only `ui.cpp` and Adafruit-GFX are the real thing. Everything the screens ask about — the
battery, the clock, the reminders, the habits, the steps, the weather, the song — is answered
by `preview.cpp` with made-up values, and `stubs/` holds just enough of Arduino, `Wire` and the
OLED driver to compile on a PC (the stub "display" keeps the same 128×64 one-bit buffer in
memory instead of sending it over I²C).

To see a different case, change the numbers near the top of `preview.cpp` (`fakeStreak`,
`fakeSteps`, the reminders, the weather…) or add another `uiSomething(); dump("name");` pair in
`main()`, then build and run again.

## If the build can't find Adafruit-GFX

`build.sh` looks in `~/Arduino/libraries/Adafruit_GFX_Library/src`. Point it somewhere else
with `GFX_DIR=/path/to/Adafruit_GFX_Library/src ./build.sh`, or install the library:

```bash
arduino-cli lib install "Adafruit GFX Library"
```

`to_png.py` needs Python with [Pillow](https://pypi.org/project/pillow/) (`pip install pillow`).
