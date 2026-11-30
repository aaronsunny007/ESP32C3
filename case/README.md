# Panda case

A panda-shaped case for the Bag Clip that you order from an online 3D printing service.
It's two parts that click together, with no screws:

- **front** (print in white): the screen window, a paw pressed into the front and a shallow
  blush on each cheek. The paw is the touch spot, because the TTP223 sits right behind it.
  A second, smaller paw is cut right through the left side (seen from the front): the sound
  grille for the buzzer.
- **back** (print in black): the ears and the slots for the badge clip's strap. The same
  file also holds the panda's face: one **mask** piece and a nose, laid next to the back.
  They print in black with it and are glued onto the white front. The mask covers the top
  of the face with a droop at each outer corner, like a real panda's eye patches, and the
  screen sits inside it — so the panda's eyes are the ones the firmware draws on the OLED.

![panda case](../docs/images/panda_case_preview.png)

| | 0.96" screen | 1.3" screen |
|---|---|---|
| Size (width x height x thickness) | 41.7 x 47.2 x 19 mm, 44.7 x 54 mm over the ears | 42.6 x 57.7 x 19 mm, 46.5 x 66 mm over the ears |
| Head shape | 9 mm corners | 12 mm corners (rounder) |
| Files to upload | `stl/panda_case_front_096.stl` + `stl/panda_case_back_096.stl` | `stl/panda_case_front_13.stl` + `stl/panda_case_back_13.stl` |

Order only the pair that matches the screen you'll fit.

If the printing service takes only one file, upload `stl/panda_case_plate_096.stl` or
`stl/panda_case_plate_13.stl` instead. It has both parts side by side, so it prints in
one colour: choose white and colour the ears, eye patches and nose with a black paint marker, or ask the
service whether it can print the back in black.

## Before you order: measure 5 things

The case is built around typical sizes for these parts. Most cheap boards match, but some
are off by about 1 mm, so measure yours with a ruler once they arrive:

| Part | Expected size | Name in `panda_case.scad` |
|---|---|---|
| Screen board (pins along the top) | 0.96": 27.3 x 27.8 mm, 1.3": 35.4 x 33.5 mm | `pcb` |
| Screen glass | 0.96": 26.7 x 19.3 mm, 1.3": 34.5 x 23.0 mm | `glass` |
| Board top edge down to the top edge of the glass | 0.96": 4.3 mm, 1.3": 4.6 mm | `glass_top` |
| LiPo (with its little circuit board on the end) | 20 x 42 mm, no thicker than 6.3 mm | `batt` |
| TP4056 charger board | 17.3 x 28 mm | `chg` |

If they're all within about 0.5 mm, order the files as they are. If one is further off,
send me the numbers and I'll update the files. If you have OpenSCAD, you can also change
them yourself and run `sh case/export.sh`.

## Ordering

Upload the two STL files to any online 3D printing service: JLC3DP ships to India, and
many Indian services and local maker shops take STL files too (search "3D printing service
upload STL").

- **Material:** PLA or PETG (FDM) is the cheapest and fine. Resin (SLA) gives a
  smoother, shinier finish if the price is OK.
- **Colour:** front in **white**, back in **black**. The ears belong to the back, and the
  mask and nose are in the back's file too, so all of those come out black. If the service
  says the back file has several parts (shells) in it, that's expected: it's the back plus
  the mask and the nose.
- **If the service asks for settings:**
  - 0.2 mm layers (0.12–0.16 mm looks nicer), 3 walls, 20 % infill.
  - No supports needed. The files are already laid flat in the right way: the front
    part face down, and the back part back down with the ears pointing up.
- **Size check:** the service shows the part size after upload. It should match the
  table above (front about 42 x 47 x 17 mm for the 0.96").

## Putting it together

Do this after pre-flight stages 1–5 pass (`PROJECT.md`), so you only close a clip that works.

1. **Screen.** Solder its 4 wires from the back of the board, with no header pins, to
   save depth. Drop the glass into the pocket behind the window and hold it with a few
   dots of hot glue on the board's edges.
2. **Panda face.** The mask has two little pins on its back. Push them into the two holes
   below the screen (the droops point down and outwards) and glue with a drop of
   superglue. Press the nose into its pocket under the mask with a drop of superglue too.
   Keep glue off the screen window. The mask stands 1.2 mm proud of the white front, so
   the screen sits in a shallow recess.
3. **Touch sensor.** Glue the TTP223 into the shallow pocket behind the paw, with the
   flat touch-pad side against the plastic. It senses through the 1–1.4 mm of plastic left
   there.
4. **Slide switch.** Push its lever out through the slot on the right side (seen from
   the front). Glue the switch between the two ribs.
5. **Buzzer** (12 mm piezo disc). Drop it between the three little nubs on the inside of
   the left wall, over the paw-shaped holes, brass side against the wall. Glue it only
   round the edge, so the middle can still vibrate.
6. **Battery.** Wrap it in Kapton or electrical tape and foam-tape it to the back of the
   screen board.
7. **Charger and ESP32.** Stick both, components facing the battery, onto the inside of
   the black back with thin double-sided tape:
   - The charger goes on the right (seen from the front), the ESP32 on the left.
   - Their USB-C sockets face down, against the bottom edge, and their top edges sit
     against the little stops.
   - Check both sockets line up with the two openings in the bottom before the tape
     sets.
   - The wires from the screen, touch sensor and switch to these boards need to be about
     6–8 cm long. Then the back can lie open next to the body while you work.
8. **Close.** Fold the wires in and press the back on until it clicks.
   - If it's loose, put a strip of thin double-sided tape on the lip.
   - To open it again, pry gently at the bottom edge next to the USB openings.
9. **Badge clip.** Thread its strap in through one slot on the back, out of the other,
   and snap it.
   - This keeps the metal clip above the head, away from the ESP32's antenna.
   - If your clip has no strap, glue its plate to the flat back below the heart with
     epoxy.

**Charging:** use the opening on the right, marked with a little lightning bolt; that's
the TP4056. The left opening is the ESP32's socket, for uploading new firmware.

## Notes

- The ears are part of the black back and wrap over the top of the white body. A drop of
  superglue where they touch the head makes them extra solid, but then the case won't
  open.
- `PART = "both"` or `"open"` in the .scad file shows the assembled or pulled-apart case
  in OpenSCAD; `"face"` shows just the black mask and nose.
- The 1.3" body is the round-headed one (12 mm corners). The 0.96" body keeps 9 mm
  corners: on the shorter case a 12 mm corner leaves no flat wall for the buzzer disc.
- The file checks that everything fits: OpenSCAD stops with a message if a size change
  makes a part hit a corner.
