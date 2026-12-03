# Panda case

A panda-shaped case for the Bag Clip that you order from an online 3D printing service.
It's two parts that click together, with no screws:

- **front** (print in white): the screen window and a paw pressed into the front. The paw
  is the touch spot, because the TTP223 sits right behind it. A second, smaller paw sits in
  the bottom-left corner of the face, and this one is cut right through: it's the sound
  grille, with the buzzer standing behind it. The two are easy to tell apart — the touch paw
  is a solid dimple in the middle, the sound paw is a set of holes off to one side.
- **back** (print in black): the ears, a closed ring above the head for a keyring or a bag
  strap, and the slots for a badge clip's strap. The same
  file also holds the panda's face: two eye patches and a nose, small loose pieces laid
  next to the back. They print in black with it and are glued onto the white front, so
  the clip looks like a panda: the screen sits between the droopy black eye patches, and
  the nose sits between the screen and the paw.

![panda case](../docs/images/panda_case_preview.png)

Printed for real on 3 Dec 2026 — FDM PETG, white front and black back, 0.12–0.16 mm
layers, no supports, ₹300 including delivery from a local shop in Hyderabad:

![the printed case](../docs/images/case_printed.jpg)

| | 0.96" screen | 1.3" screen |
|---|---|---|
| Body (width x height x thickness) | 42 x 47 x 20 mm | 50 x 55 x 20 mm |
| Overall, ears and ring included | 45 x 59 mm | 53 x 67 mm |
| Files to upload | `stl/panda_case_front_096.stl` + `stl/panda_case_back_096.stl` | `stl/panda_case_front_13.stl` + `stl/panda_case_back_13.stl` |

Order only the pair that matches the screen you'll fit.

If the printing service takes only one file, upload `stl/panda_case_plate_096.stl` or
`stl/panda_case_plate_13.stl` instead. It has both parts side by side, so it prints in
one colour: choose white and colour the ears, eye patches and nose with a black paint marker, or ask the
service whether it can print the back in black.

## How tight is it?

Every pocket is cut `slack` (0.3 mm) larger than its part on each side, so things drop in
rather than press in, and print tolerance has somewhere to go. Glue and foam tape take the
slack up, exactly as they already do for the screen and the touch board. The one fit that
is deliberately tight is the join between the two halves: that is a snap, set by `fit`.

## Before you order: measure these

The case is built around typical sizes for these parts. Most cheap boards match, but some
are off by about 1 mm, so measure yours with a ruler once they arrive:

| Part | Expected size | Name in `panda_case.scad` |
|---|---|---|
| Screen board (pins along the top) | 0.96": 27.3 x 27.8 mm, 1.3": 35.4 x 33.5 mm | `pcb` |
| Screen glass | 0.96": 26.7 x 19.3 mm, 1.3": 34.5 x 23.0 mm | `glass` |
| LiPo (with its little circuit board on the end) | 20 x 42 mm, no thicker than 6.3 mm | `batt` |
| TP4056 charger board | 17.3 x 28 mm | `chg` |
| Buzzer | 12 mm across; 1.3": up to 10 mm tall, 0.96": a flat disc only | `buzz_d`, `buzz_h` |

**You no longer have to measure `glass_top`** (board top edge down to the top of the glass).
Nobody publishes it and it is awkward to measure, so the case stops depending on it: the
glass seats in its pocket and the board rides up or down to suit, with 3 mm of headroom
above it on the 1.3". Anything from about 2 to 7.6 mm works.

If the rest are within about 0.5 mm, order the files as they are. If one is further off,
send me the numbers and I'll update the files. If you have OpenSCAD, you can also change
them yourself and run `sh case/export.sh`.

## Ordering

Upload the two STL files to any online 3D printing service: JLC3DP ships to India, and
many Indian services and local maker shops take STL files too (search "3D printing service
upload STL").

- **Material:** PLA or PETG (FDM) is the cheapest and fine. Resin (SLA) gives a
  smoother, shinier finish if the price is OK.
- **Colour:** front in **white**, back in **black**. The eye patches and nose are in the
  back's file, so they come out black too. If the service says the back file has
  several parts (shells) in it, that's expected: it's the back plus the 3 face pieces.
- **If the service asks for settings:**
  - 0.2 mm layers (0.12–0.16 mm looks nicer), 3 walls, 20 % infill.
  - No supports needed. The files are already laid flat in the right way: the front
    part face down, and the back part back down with the ears pointing up.
- **Size check:** the service shows the part size after upload. The **front** should match
  the body size in the table above (50 x 55 x 18 mm for the 1.3"). The **back** will read
  much taller than the case — about 53 x 90 mm — and that is correct: the three little face
  pieces lie on the plate below the back, so they are inside its bounding box.

## Putting it together

Do this after pre-flight stages 1–5 pass (`PROJECT.md`), so you only close a clip that works.

1. **Screen.** Solder its 4 wires from the back of the board, with no header pins, to
   save depth. Drop the glass into the pocket behind the window and hold it with a few
   dots of hot glue on the board's edges.
2. **Panda face.** Each eye patch has two little pins on its back. Push them into the
   two holes beside the screen (the droopy end of each patch points down and outwards)
   and glue with a drop of superglue. Press the nose into its pocket under the screen
   with a drop of superglue too. Keep glue off the screen window.
3. **Touch sensor.** Glue the TTP223 into the shallow pocket behind the paw, with the
   flat touch-pad side against the plastic. It senses through the 0.9 mm of plastic left
   there — it reads a finger through it and never needs pressing.
4. **Slide switch.** Push its lever out through the slot on the right side (seen from
   the front). Glue the switch between the two ribs.
5. **Buzzer.** On the 1.3", the can stands upright on the inside of the **front** wall, in
   the bottom-left corner behind the small paw-shaped holes. Its rim drops into the round
   seat cut there; put a ring of glue round the rim to hold it. The seat takes a standard
   active can, 12 mm across and up to 10 mm tall. On the 0.96" only a flat piezo disc fits,
   on the side wall, held by three nubs. Either way glue round the rim only, never across
   the face, or the buzzer cannot vibrate.
6. **Battery.** Wrap it in Kapton or electrical tape and foam-tape it to the back of the
   screen board. **Tape it about 2 mm off-centre, towards the charging side** (the right,
   seen from the front). The cell hangs below the screen board right beside the buzzer; dead
   centre still fits, with 0.75 mm to spare, but shifting it over gives the buzzer room to
   breathe.
7. **Charger and ESP32.** Stick both, components facing the battery, onto the inside of
   the black back with thin double-sided tape:
   - **Tape at the edges of each board only, never a pad across the middle.** BOOT and
     RESET are on the face that looks at the cell. Anything holding BOOT down when the
     board resets puts it into download mode and the clip looks dead. The two ribs
     moulded beside the boards are there to take the cell's weight for the same reason —
     don't trim them off.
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
9. **Hanging it up.** Thread a keyring or a split ring through the closed ring above the
   head. Prefer a nylon ring: a steel one sits close to the ESP32-C3's antenna.
   - There are still two slots in the back for a badge clip's strap, if you'd rather use
     one. Thread it in through one slot and out of the other. That keeps the metal clip
     above the head, away from the antenna.

**Charging:** use the opening on the right, marked with a little lightning bolt; that's
the TP4056. The left opening is the ESP32's socket, for uploading new firmware.

## Notes

- The ears are part of the black back and wrap over the top of the white body. A drop of
  superglue where they touch the head makes them extra solid, but then the case won't
  open.
- `PART = "both"` or `"open"` in the .scad file shows the assembled or pulled-apart case
  in OpenSCAD.
- The file checks that everything fits: OpenSCAD stops with a message if a size change
  makes a part hit a corner.
- The hook is 4.6 mm thick so it can't snap, which means it reaches forward past the back
  plate. The front has a matching notch in its top wall for it to sit in — without that
  the two halves don't close, so don't remove it if you edit the outline.
