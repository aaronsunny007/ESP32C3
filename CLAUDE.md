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
