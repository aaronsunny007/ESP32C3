# Project rules for the Bag Clip firmware

These rules apply to any change to the OLED UI in `firmware/bag_clip/`. Follow them strictly.

## Display stack

1. **Driver:** the 128x64 SH1106 panda display uses U8g2, constructed as
   `U8G2_SH1106_128X64_NONAME_F_HW_I2C`.
2. **Bus speed:** call `u8g2.setBusClock(400000)` at startup. Keep the I2C bus at 400 kHz.
3. **Frame cycle:** each frame is exactly one `clearBuffer()` ... draw calls ... `sendBuffer()`.
   Never send partial updates.

## Timing

4. **No blocking:** do not call `delay()` in UI or animation code. Drive all animation from
   `millis()` deltas.
5. **Frame rate:** the render loop targets 50 FPS (a 20 ms frame interval). Compute the delta
   time each frame and pass it to the animation code.

## Motion

6. **Easing:** every UI transition, scrolling menu, and character or eye movement uses
   exponential ease-out:

   ```cpp
   val += (target - val) * 0.25f;
   ```

   Do not use linear steps, fixed-frame jumps, or `delay()` to move things. If a frame-rate
   independent form is needed, scale the factor by delta time, but keep 0.25 as the base
   response.

## Visual hierarchy

7. **Fonts:** use `u8g2_font_helvB08_tr` for headings and body text, or `u8g2_font_6x10_tf`
   where a fixed-width grid helps.
8. **Shapes:** use rounded cards with `drawRFrame` (outline) and `drawRBox` (filled). Avoid
   bare lines and bare text where a card fits.
9. **Padding:** keep at least 4 px of margin between content and the screen or card edge.
10. **Micro-animations:** use subtle motion only, such as a blinking cursor, a smooth progress
    bar (eased per rule 6), or a bouncing selection pill. Do not add busy or flashing effects.

## Assets

11. **Separation:** all custom icons and sprites live in `firmware/bag_clip/assets.h` as
    `PROGMEM` XBM arrays (`static const unsigned char ... [] PROGMEM`). This lets bitmaps
    exported from Lopaka be swapped in by replacing that file. UI code refers to assets by
    name only and never embeds bitmap data itself.

## Working rules

- Change one rule-driven area at a time, and build with `arduino-cli` before committing.
- Do not commit generated build output.

## U8g2 migration notes

These are facts checked against the U8g2 source (U8g2_Arduino, master) and the current firmware. Read them before migrating `ui.cpp`.

- **Pins go in the constructor.** Build the display as
  `U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, OLED_SCL, OLED_SDA);`.
  If the pins are left out, U8g2 calls `Wire.begin()` with no arguments, which uses the
  board's default I2C pins, not GPIO 8 and 9.
- **Bit order differs.** The current pictures (`greeting_img.h`, `panda_anim.h`, `mood_img.h`,
  `music_img.h`, `outfit_img.h`) are Adafruit-style: the leftmost pixel is the top bit of each
  byte. `drawXBMP` and `drawXBM` expect XBM order, where the leftmost pixel is the lowest bit.
  Either flip the bits of each row before drawing, or export the pictures again as XBM.
  The icons in `assets.h` must be XBM order.
- **Transparency.** U8g2 draws the 0 bits of a bitmap by default. Call `setBitmapMode(1)` once
  so only the lit pixels are drawn, as Adafruit does.
- **Coordinates are unsigned 16-bit.** `U8G2_16BIT` is set in `u8g2.h`, so a negative x or y wraps
  to a large number and is clipped. Some sprites move past the left edge (bamboo, leaves, the
  clouds), so clip the coordinates in code before drawing.
- **Text.** Use `setFont(u8g2_font_helvB08_tr)` (or `u8g2_font_6x10_tf`) with `setFontPosTop()`,
  so `y` is the top of the text as in Adafruit. Use `getStrWidth()` for centring and right
  alignment, not `strlen * 6`. The "\x10" triangle is not in these fonts, so draw it as a shape
  or use ">".
- **Selection pill.** Draw the pill with draw colour 2 (XOR) over white text. The text then
  shows black inside the pill wherever the pill moves, so the easing needs no second text colour.
- **Frame rate.** Use the 50 FPS (20 ms) cap from working rule 5 for the moving screens.
  `menu.cpp` only redraws the list when the selection changes, so the eased pill and scrollbar
  stay still between presses. Making them glide needs `menu.cpp` to redraw about every 20 ms
  while they are still moving.
- **Blocking calls to remove.** `uiBegin()` has `delay(300)` and `delay(100)`. `uiGreetingHatOff()`
  waits with `delay()` between frames. The second one is called from `bag_clip.ino`, so making it
  non-blocking also needs a change to `bag_clip.ino`.
- **Build.** When the migration lands, the Arduino CLI and CI install lists (`build.yml` and the
  header comment in `bag_clip.ino`) must add the `U8g2` library and drop `Adafruit SH110X` and
  `Adafruit GFX Library` if nothing else uses them.
