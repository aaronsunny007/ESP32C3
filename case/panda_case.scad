// Panda case for the Bag Clip: a white body with the screen in front and a black back
// with the ears. Two printed parts, no screws: the back clicks in.
//
// HOW TO USE
//   1. Set DISPLAY below to the screen you'll fit ("0.96" or "1.3").
//   2. When your parts arrive, measure them with a ruler and check the numbers marked
//      MEASURE (see case/README.md). Most cheap modules match, but some differ by ~1 mm.
//   3. Export the two STLs (OpenSCAD: set PART, F6, File -> Export -> STL), or run
//      case/export.sh, and upload them to an online 3D printing service.
//
// Coordinates: x across (0 = middle), y up (0 = bottom outside edge), z from the front
// face (z = 0) towards the back. Seen from the front, +x is on the LEFT.

DISPLAY = "0.96";   // "0.96" (SSD1306 board) or "1.3" (SH1106 board)
PART    = "both";   // "front", "back" (each laid flat for printing; "back" also holds the black face
                    // pieces), "plate" (everything side by side in one file, for services that take one
                    // file), "both" (assembled), "open" (exploded view)

$fn = 64;
fit = 0.25;         // clearance between the two parts (0.2-0.3 suits most print services)
slack = 0.3;        // clearance per side around every part pocket, so parts drop in rather
                    // than press in. Glue and foam tape take the slack up on assembly.
round_f = 2.8;      // how far the front face's edge is rounded over (the soft front)
round_b = 1.2;      // and the back plate's outer edge (must stay under lid_t)

is13 = DISPLAY == "1.3";

// ---------------- the screen module (MEASURE) ----------------
pcb        = is13 ? [35.4, 33.5] : [27.3, 27.8];   // board width x height (pins along the top)
glass      = is13 ? [34.5, 23.0] : [26.7, 19.3];   // the glass panel on the front
glass_top  = is13 ? 4.6 : 4.3;    // board top edge (pin side) down to the top edge of the glass
aa         = is13 ? [29.4, 14.7] : [21.7, 10.9];   // the lit area (128 x 64 pixels)
aa_top     = is13 ? 2.2 : 1.9;    // top edge of the glass down to the first row of pixels
oled_gap   = is13 ? 3.0 : 0.6;    // board top edge to the inside of the case top. The glass
                                  // seats in its pocket and the board rides to suit, so this
                                  // gap is what absorbs an unknown glass_top: the board can
                                  // sit up to this much higher than the nominal drawing.

// ---------------- other parts (MEASURE) ----------------
esp   = [18.0, 22.5];   // ESP32-C3 SuperMini, USB-C on a short edge
chg   = [17.3, 28.0];   // TP4056 Type-C charger board
ttp   = [15.0, 11.0];   // TTP223 touch board
batt  = [20.0, 42.0];   // 602040 LiPo seen from the front (6 mm thick), with its little circuit board
sw_y  = 20;             // height of the slide switch (from the inside bottom)
sw_w  = 7.0;            // slide switch body length (the ribs grip it with slack each side)
buzz_d = 12;            // buzzer diameter (MEASURE)
buzz_h = is13 ? 10.0 : 0.6;  // how tall the buzzer is (MEASURE). The common active can is
                        // 12 x 9.5 mm (some 9.7), so 10 covers it; a flat piezo disc is ~0.6.
buzz_front = is13;      // where the buzzer lives. A 9.5 mm can cannot stand on the side wall:
                        // it would reach across onto the screen board. So on the 1.3" it
                        // stands on the inside of the FRONT wall instead, in the bottom corner
                        // beside the touch paw, with its grille in the front face. The 0.96"
                        // body is too narrow for that, so its flat disc stays on the side wall.
buzz_seat = 0.6;        // how far the can's rim sinks into the inside of the front wall
buzz_x = 16.75;         // front-mounted: centre across, between the cell's edge and the wall
buzz_y = is13 ? 7.5 : 30.5;   // centre height from the inside bottom (1.3": level with the paw)
buzz_z = 8.2;           // side-mounted only: distance from the front face
brd_stack = 4.4;        // board plus its tallest component, measured forward from the back plate
rib_z0 = 11.6;          // cell-guard ribs stand from the back plate forward to here

// ---------------- the case ----------------
in_w   = is13 ? 47 : 38.5;   // inside width (1.3": room for the buzzer beside the screen board)
in_h   = is13 ? 52 : 44;     // inside height
wall   = 1.6;                // side walls
front  = 1.8;                // front wall (the touch pad senses through it)
lid_t  = 1.6;                // back plate
rim_z  = 18;                 // front face to the back plate: screen 5 + battery 6.3 + boards 5,
                             // leaving ~2.4 mm spare over a cell that swells with age
r_top  = 9;                  // outside corner radius at the top (round panda head)...
r_bot  = 4;                  // ...and the bottom (flatter, so the boards fit in the corners)
out_w  = in_w + 2 * wall;
out_h  = in_h + 2 * wall;
depth  = rim_z + lid_t;

ear_r  = 8;
ear_x  = out_w / 2 - 6.5;
ear_y  = out_h - 1.5;
ear_z0 = 4;                  // ears start this far behind the front face

usb_z0 = 9.3;                // USB-C openings run from here to the back
usb_w  = 13;                 // wide enough for the plug's plastic body, not just the socket
board_gap = 1.0;             // boards' clearance to the side walls
chg_x  = -(in_w / 2 - board_gap - chg[0] / 2);  // charger on the right (seen from the front)
esp_x  =  (in_w / 2 - board_gap - esp[0] / 2);  // ESP32 on the left
board_y0 = 1.0;              // boards' USB edge, from the inside bottom (the socket sticks out a little)
ttp_cy = 7.5;                // touch pad centre, from the inside bottom
lip_from = max(board_y0 + chg[1], board_y0 + esp[1]) + 1;  // side lips only above the boards
strap_y1 = in_h - fit - 1.2 - 0.4;
strap_y0 = strap_y1 - 12;

// ---------------- the hanging hook ----------------
// A closed ring above the head, between the ears, so the clip can hang from a bag strap,
// a zip pull or a key ring. It lies in the same plane as the back plate, so it prints
// flat with no supports and the print layers run across the pull rather than along it.
// Set HOOK = false if you only want the badge-clip strap, or HOOK_OPEN = true for a
// thinner open crook you can slip on without threading (weaker: it can spread open).
HOOK      = true;
HOOK_OPEN = false;           // false: a closed ring on a solid gusset -- the strong one
                             // true:  a thin crook with a gap, slips on without threading
hook_in   = 3.2;             // inside radius of the ring (a 6 mm strap or a key ring passes)
hook_t    = 3.2;             // how thick the ring wall is
hook_cy   = out_h + 5.0;     // centre of the ring: clear of the ears, so it can be this fat
hook_foot = 5.5;             // half-width where the gusset meets the head
hook_y0   = wall + strap_y1 + 0.4;   // the root sits just ABOVE the strap slots, so no slot
                                     // is ever cut through it, and lands on the strap-channel
                                     // box, which is the thickest part of the back plate
hook_z0   = rim_z - 3.0;     // 4.6 mm thick: the ring is deeper than the plate it grows from
hook_x    = HOOK_OPEN ? -(hook_in + hook_t / 2) : 0;

// ---- sanity checks: everything fits inside the rounded corners ----
function inside(p, w, h, rt, rb) =
    let(x = abs(p[0]), y = p[1])
    y < 0 || y > h ? false :
    y > h - rt ? x <= w / 2 - rt + sqrt(max(0, rt * rt - pow(y - (h - rt), 2))) :
    y < rb     ? x <= w / 2 - rb + sqrt(max(0, rb * rb - pow(rb - y, 2))) :
    x <= w / 2;
function in_case(p) = inside(p, in_w, in_h, r_top - wall, r_bot - wall);
// a whole disc of radius r centred on (cx, cy) fits inside the cavity, corners included
function disc_in_case(cx, cy, r) =
    len([for (a = [0:15:345]) if (!in_case([cx + r * cos(a), cy + r * sin(a)])) 1]) == 0;
assert(in_case([pcb[0] / 2, in_h - oled_gap]), "screen board hits the top corners");
assert(in_case([pcb[0] / 2, in_h - oled_gap - pcb[1]]), "screen board too tall");
assert(in_h - oled_gap - pcb[1] > ttp_cy + ttp[1] / 2 + 1, "screen board overlaps the touch pad");
assert(in_case([batt[0] / 2, batt[1] + 1]) && batt[1] + 1 < in_h, "battery too long");
assert(in_case([chg_x - chg[0] / 2, board_y0]) && in_case([esp_x + esp[0] / 2, board_y0]), "boards hit the bottom corners");
assert(chg_x + chg[0] / 2 < esp_x - esp[0] / 2 - 0.8, "boards overlap");
assert(strap_y0 > lip_from - 1, "strap channel overlaps the boards");
// the hook: the ring must clear the ears, the gusset must clear them at its root, and the
// root must sit above the strap slots so no slot is ever cut through it
function ear_edge_at(y) = abs(y - ear_y) >= ear_r ? ear_x : ear_x - sqrt(ear_r * ear_r - pow(y - ear_y, 2));
assert(!HOOK || sqrt(pow(ear_x, 2) + pow(hook_cy - ear_y, 2)) > ear_r + hook_in + hook_t + 0.5, "the hook ring crowds the ears");
assert(!HOOK || HOOK_OPEN || hook_foot + 0.5 < ear_edge_at(hook_y0), "the hook gusset runs into the ears");
assert(!HOOK || hook_y0 > wall + strap_y1, "a strap slot cuts through the hook root");
assert(!HOOK || hook_z0 < rim_z - 1.5, "the hook is no thicker than the back plate");
// the buzzer. Front-mounted (1.3"): the can stands in the bottom corner beside the touch
// paw, so it must clear the cell, the touch board, the side wall and the bottom corner, stay
// below the glass pocket, and not reach back onto the boards on the back plate.
// Side-mounted (0.96"): the holder must stay on the flat wall, clear of the ESP32 below and
// of the front wall and the back's lip, and must not reach across onto the screen board.
buzz_cup = !buzz_front && buzz_h > 1.5;    // a can on the wall needs a cup; a disc needs nubs
buzz_or = buzz_cup ? buzz_d / 2 + slack + 1.2 : buzz_d / 2;   // how far the holder reaches out
buzz_r  = buzz_d / 2 + slack;              // the seat the can's rim drops into
assert(!buzz_front || buzz_x - buzz_d / 2 > batt[0] / 2 + 0.3, "the buzzer runs into the battery");
assert(!buzz_front || buzz_x - buzz_r > ttp[0] / 2 + slack + 0.3, "the buzzer runs into the touch board");
assert(!buzz_front || buzz_x + buzz_d / 2 < in_w / 2 - 0.3, "the buzzer runs into the side wall");
assert(!buzz_front || disc_in_case(buzz_x, buzz_y, buzz_r), "the buzzer seat runs off the inside of the case");
assert(!buzz_front || wall + buzz_y + buzz_r < (wall + in_h - oled_gap - glass_top - glass[1] - 0.2) - 0.3,
       "the buzzer runs into the screen's glass pocket");
assert(!buzz_front || front - buzz_seat + buzz_h < rim_z - brd_stack - 0.3,
       "the buzzer is too tall: it reaches the boards on the back plate");
assert(!buzz_front || buzz_seat < front - 0.8, "the buzzer seat leaves too little front wall");
assert(buzz_front || (buzz_y - buzz_or > board_y0 + esp[1] && buzz_y + buzz_or < in_h - (r_top - wall)), "buzzer cup off the flat part of the wall");
assert(buzz_front || (buzz_z - buzz_d / 2 >= front - 0.2 && buzz_z + buzz_or < rim_z - 2), "buzzer cup hits the front or the back's lip");
assert(buzz_front || in_w / 2 - buzz_h - slack > pcb[0] / 2, "the buzzer is too deep: it runs into the screen board");

// ---------------- shapes ----------------
module rrect4(w, h, rt, rb) {   // rounded rectangle, bottom edge on y = 0
    hull() {
        for (s = [-1, 1]) {
            translate([s * (w / 2 - rt), h - rt]) circle(r = rt);
            translate([s * (w / 2 - rb), rb]) circle(r = rb);
        }
    }
}
module outline2d(d = 0) translate([0, -d]) rrect4(out_w + 2 * d, out_h + 2 * d, r_top + d, r_bot + d);
module inner2d(d = 0) translate([0, wall - d]) rrect4(in_w + 2 * d, in_h + 2 * d, r_top - wall + d, r_bot - wall + d);
module ear2d() for (s = [-1, 1]) translate([s * ear_x, ear_y]) circle(r = ear_r);

// a convex 2D shape (children) made solid from z0 to z1, front and back edges rounded
module rounded_solid(z0, z1, rf, rb) {
    hull() for (a = [0:15:90]) {
        translate([0, 0, z0 + rf - rf * sin(a)]) linear_extrude(0.01) offset(r = -(rf - rf * cos(a))) children();
        translate([0, 0, z1 - rb + rb * sin(a) - 0.01]) linear_extrude(0.01) offset(r = -(rb - rb * cos(a))) children();
    }
}

module paw2d() {               // a paw print, about 12 x 10 mm
    hull() for (p = [[-2.6, -2.6], [2.6, -2.6], [0, -0.6]]) translate(p) circle(r = 2.1);
    for (p = [[-4.6, 1.9], [-1.6, 4.0], [1.6, 4.0], [4.6, 1.9]]) translate(p) scale([1, 1.25]) circle(r = 1.35);
}
module bolt2d() polygon([[0.9, 3], [-1.2, -0.2], [0.1, -0.2], [-0.9, -3], [1.2, 0.4], [-0.1, 0.4]]);
module heart2d() { for (s = [-1, 1]) translate([s * 1.3, 0.6]) circle(r = 1.5); polygon([[-2.65, 0.1], [2.65, 0.1], [0, -2.9]]); }

// the hook: a closed ring carried on a solid gusset that widens all the way down to the
// head, so there is no thin neck to snap and no sharp corner for a crack to start in.
module hook2d() {
    if (HOOK_OPEN) difference() {      // the old open crook, kept for anyone who wants it
        union() {
            translate([0, hook_cy]) circle(r = hook_in + hook_t);
            translate([hook_x - hook_t / 2, hook_y0]) square([hook_t, hook_cy - hook_y0]);
        }
        translate([0, hook_cy]) circle(r = hook_in);
        translate([0, hook_cy]) rotate(-85) polygon([[0, 0], [20, 0], [20 * cos(80), 20 * sin(80)]]);
    } else difference() {
        hull() {
            translate([0, hook_cy]) circle(r = hook_in + hook_t);
            translate([-hook_foot, hook_y0]) square([2 * hook_foot, 0.01]);
        }
        translate([0, hook_cy]) circle(r = hook_in);
    }
}

// ---------------- front: the white body ----------------
aa_cy  = wall + in_h - oled_gap - glass_top - aa_top - aa[1] / 2;
gl_top = wall + in_h - oled_gap - glass_top;
gl_bot = gl_top - glass[1] - 0.2;

// ---------------- the panda face: black pieces on the white front ----------------
// Two black eye patches, one at each end of the screen, droop outwards like a real
// panda's, and a small black nose goes between the screen and the paw. They print in
// black, in the same file as the back, and are glued on: each patch has two pins that go
// into holes in the front, the nose sits in a shallow pocket.
win      = aa + [3.4, 3.4];                 // the patches stop clear of the lit area
mask_t   = 1.2;                             // the patches stand this far proud of the front
patch_r  = is13 ? [7.5, 10.0] : [6.5, 9.0]; // each eye patch: half-width, half-height
patch_x  = win[0] / 2 - (is13 ? 1.5 : 0.5);   // about centred on the end of the screen
patch_y  = aa_cy - (is13 ? 3.5 : 2.5);      // a little low, so they droop below the screen
patch_tilt = 25;                            // degrees the patches lean out at the bottom
pin_d    = 1.5;
pin_x    = glass[0] / 2 + 0.2 + 0.8 + pin_d / 2 + 0.2;   // pins clear of the glass pocket behind
pin_dy   = 3.5;                             // pins this far above and below the patch centre
nose_y   = (gl_bot + wall + ttp_cy + ttp[1] / 2 + 0.3) / 2;
nose_pocket = 0.8;                          // the nose sits in this, standing 0.4 mm proud

module patch_oval2d(s) intersection() {
    translate([s * patch_x, patch_y]) rotate(s * patch_tilt) scale(patch_r) circle(r = 1);
    outline2d(-(round_f + 0.7));   // stay on the flat of the face, inside the rounded edge
}
module patch2d(s) difference() {   // the oval with the screen's corner cut out of it
    patch_oval2d(s);
    translate([0, aa_cy]) offset(r = 0.6) square(win - [1.2, 1.2], center = true);
}
function pin_p(s, k) = [s * pin_x, patch_y + k * pin_dy];
module nose2d() hull() { for (s = [-1, 1]) translate([s * 1.6, 0.6]) circle(r = 1.0); translate([0, -1.0]) circle(r = 0.8); }

// the pieces where they sit on the case (the front face is z = 0, so they reach into -z)
module patch_piece(s) {
    // rounded_solid() hulls its shape, so round the whole oval and then cut the screen out
    translate([0, 0, -mask_t]) intersection() {
        rounded_solid(0, mask_t, 0.5, 0) patch_oval2d(s);
        translate([0, 0, -0.1]) linear_extrude(mask_t + 0.2) patch2d(s);
    }
    for (k = [-1, 1]) translate([pin_p(s, k)[0], pin_p(s, k)[1], -0.01]) cylinder(d = pin_d, h = 0.81, $fn = 24);
}
module mask_piece() for (s = [-1, 1]) patch_piece(s);
module nose_piece() translate([0, nose_y, -0.4]) rounded_solid(0, 1.2, 0.4, 0) offset(r = -0.1) nose2d();

// laid face down for printing, below the part they go with
module face_pieces_flat() {
    for (s = [-1, 1]) translate([s * (2 * patch_r[0] - patch_x + 2), -patch_y - patch_r[1] - 4, mask_t]) patch_piece(s);
    translate([0, -nose_y - patch_r[1] - 6, 0.4]) nose_piece();
}

function in_patch(p, s) = let(q = p - [s * patch_x, patch_y], c = cos(-s * patch_tilt), n = sin(-s * patch_tilt),
                              r = [q[0] * c - q[1] * n, q[0] * n + q[1] * c]) pow(r[0] / patch_r[0], 2) + pow(r[1] / patch_r[1], 2) < 0.75;
for (k = [-1, 1]) assert(in_patch(pin_p(1, k), 1), "a pin sticks out of its eye patch");
assert(pin_x + pin_d / 2 + 0.3 < in_w / 2, "the patch pins are outside the front");
assert(nose_y + 2 < gl_bot - 0.5, "the nose overlaps the screen glass pocket");

module front_part() {
    difference() {
        rounded_solid(0, rim_z, round_f, 0) outline2d();
        // the inside
        translate([0, 0, front]) linear_extrude(rim_z) inner2d();
        // the screen: a pocket the glass sits in (1 mm deep), and the window, bevelled outwards
        translate([-glass[0] / 2 - slack, gl_top - glass[1] - slack, front - 1.0]) cube([glass[0] + 2 * slack, glass[1] + 2 * slack, 2]);
        translate([0, aa_cy, 0]) hull() {
            translate([0, 0, -0.01]) linear_extrude(0.01) offset(r = 1.0) square(aa + [3.0, 3.0], center = true);
            translate([0, 0, front - 1.0]) linear_extrude(0.02) offset(r = 0.6) square(aa + [2.2, 2.2], center = true);
        }
        // the touch spot: a paw pressed 0.5 mm into the front, the touch board in a 0.4 mm
        // pocket behind it. That leaves 0.9 mm of plastic under the paw -- plenty for the
        // TTP223, which senses through it without being pressed.
        translate([0, wall + ttp_cy, -0.01]) linear_extrude(0.51) paw2d();
        translate([-ttp[0] / 2 - slack, wall + ttp_cy - ttp[1] / 2 - slack, front - 0.4]) cube([ttp[0] + 2 * slack, ttp[1] + 2 * slack, 1]);
        // the panda face: two holes for the eye patches' pins, a pocket for the nose
        for (s = [-1, 1], k = [-1, 1]) translate([pin_p(s, k)[0], pin_p(s, k)[1], -0.01]) cylinder(d = pin_d + 0.4, h = 1.0, $fn = 24);
        translate([0, nose_y, -0.01]) linear_extrude(nose_pocket + 0.01) offset(r = 0.1) nose2d();
        // USB-C openings in the bottom (charger and ESP32), open to the back
        for (x = [chg_x, esp_x]) translate([x - usb_w / 2, -1, usb_z0]) cube([usb_w, wall + 4, rim_z]);
        // a little lightning bolt next to the charging opening
        translate([chg_x - usb_w / 2 - 3, 0.4, usb_z0 + 3.5]) rotate([90, 0, 0]) linear_extrude(1) scale(0.8) bolt2d();
        // sound grille: a second, smaller paw print over the buzzer, toes up. On the 1.3" the
        // can stands on the front wall, so the grille goes through the front face next to the
        // touch paw; on the 0.96" the disc is on the side wall, so it goes through that.
        if (buzz_front) {
            // a seat for the can's rim, sunk into the inside of the front wall
            translate([buzz_x, wall + buzz_y, front - buzz_seat])
                cylinder(r = buzz_r, h = buzz_seat + 0.01);
            translate([0, 0, -0.01]) linear_extrude(front - buzz_seat + 0.02) intersection() {
                translate([buzz_x, wall + buzz_y]) scale(0.75) paw2d();
                outline2d(-(round_f + 0.5));   // never runs off the rounded edge of the face
            }
        } else translate([out_w / 2 - wall - 1, wall + buzz_y, buzz_z]) rotate([0, 90, 0])
            linear_extrude(wall + 2) scale(0.72) paw2d();
        // slide switch lever slot, right-hand side seen from the front
        translate([-out_w / 2 - 1, wall + sw_y - 2.6, 8.5 - 1.2]) cube([wall + 2, 5.2, 2.4]);
        // grooves the back's snap bumps click into
        for (s = [-1, 1]) translate([s * in_w / 2, wall + lip_from + 3.0 - 3.5, rim_z - 1.0]) rotate([-90, 0, 0]) cylinder(r = 0.7, h = 7, $fn = 24);
        // relief for the hook's gusset. The hook is 4.6 mm thick so that it cannot snap, which
        // means it reaches forward past the back plate and straight through this top wall.
        // Without this notch for it to sit in, the two halves do not close at all.
        if (HOOK) translate([0, 0, hook_z0 - 0.01]) linear_extrude(rim_z - hook_z0 + 0.02) offset(r = fit) hook2d();
    }
    // what holds the buzzer over the grille. Front-mounted, the can's rim drops into the seat
    // cut above and is glued there: there is no room for a cup ring between the cell and the
    // side wall, and none is needed for a 2 g part. On the side wall a can gets an open cup
    // and a flat disc three nubs. Glue round the rim in every case, never across the face,
    // or the buzzer cannot vibrate.
    if (buzz_cup) difference() {
        translate([in_w / 2 - buzz_h, wall + buzz_y, buzz_z]) rotate([0, 90, 0])
            cylinder(r = buzz_or, h = buzz_h);
        translate([in_w / 2 - buzz_h - 0.1, wall + buzz_y, buzz_z]) rotate([0, 90, 0])
            cylinder(r = buzz_d / 2 + slack, h = buzz_h + 0.2);
    } else if (!buzz_front) for (p = [[buzz_d / 2 + 0.9, 0], [-(buzz_d / 2 + 0.9), 0], [0, -(buzz_d / 2 + 0.9)]])
        translate([in_w / 2 - 1.0, wall + buzz_y + p[0], buzz_z + p[1]]) rotate([0, 90, 0]) cylinder(r = 0.8, h = 1.01, $fn = 16);
    // two ribs holding the slide switch (glue it between them), with slack each side
    for (dy = [-(sw_w / 2 + slack) - 1.2, sw_w / 2 + slack])
        translate([-in_w / 2 - 0.01, wall + sw_y + dy, 5.6]) cube([2.5, 1.2, 6.2]);
}

// ---------------- back: the black back with the ears ----------------
module back_part() {
    difference() {
        union() {
            // back plate (head outline plus the ears)
            rounded_solid(rim_z, depth, 0, round_b) outline2d();
            for (s = [-1, 1]) translate([s * ear_x, ear_y, 0]) rounded_solid(rim_z, depth, 0, round_b) circle(r = ear_r);
            // the ears reach forward over the top of the head
            difference() {
                for (s = [-1, 1]) translate([s * ear_x, ear_y, 0]) rounded_solid(ear_z0, rim_z + 0.01, 1.5, 0) circle(r = ear_r);
                translate([0, 0, -1]) linear_extrude(rim_z + 1) offset(r = fit) outline2d();
            }
            // lip that slips inside the body: along the top and down the sides above the boards
            translate([0, 0, rim_z - 2]) linear_extrude(2.01) intersection() {
                difference() { inner2d(-fit); inner2d(-fit - 1.2); }
                translate([-out_w, wall + lip_from]) square([2 * out_w, out_h]);
            }
            // snap bumps on the side lips. They sit low, just above where the lip starts, so
            // they stay on the straight part of the wall: higher up the head curves inwards
            // and the bump would foul the corner instead of dropping into its groove.
            for (s = [-1, 1]) translate([s * (in_w / 2 - fit - 0.25), wall + lip_from + 3.0 - 3, rim_z - 1.0]) rotate([-90, 0, 0]) cylinder(r = 0.6, h = 6, $fn = 24);
            // the hanging hook, above the head between the ears
            if (HOOK) translate([0, 0, hook_z0]) linear_extrude(depth - hook_z0) hook2d();
            // box behind the strap slots. It runs all the way up to the hook's root, so the
            // gusset lands on the thickest part of the plate instead of stepping down onto
            // bare 1.6 mm plate for the last half millimetre -- that step is exactly where a
            // hook pulled on every day would start to crack.
            translate([-9.4, wall + strap_y0, rim_z - 2.6])
                cube([18.8, max(strap_y1, HOOK ? hook_y0 - wall : 0) - strap_y0, 2.61]);
            // stops along the top edge of each board
            for (b = [[chg_x, chg], [esp_x, esp]]) translate([b[0] - b[1][0] / 2 + 2, wall + board_y0 + b[1][1] + 0.4, rim_z - 1.2]) cube([b[1][0] - 4, 0.8, 1.21]);
            // cell guards: a rib along the inner long edge of each board, standing just short
            // of the battery. BOOT and RESET face the cell, so without these a swollen cell or
            // a pad of foam can hold BOOT down at reset and leave the clip stuck in download
            // mode. The cell bears on these ribs and never on the components.
            for (b = [[chg_x + chg[0] / 2, chg[1]], [esp_x - esp[0] / 2 - 1.2, esp[1]]])
                translate([b[0], wall + board_y0, rib_z0]) cube([1.2, b[1], rim_z - rib_z0]);
        }
        // badge clip strap: in one slot, along the channel, out of the other
        translate([-7.4, wall + strap_y0 + 1, rim_z - 1.4]) cube([14.8, strap_y1 - strap_y0 - 2, 1.41]);
        for (y = [strap_y0 + 1 + 1.3, strap_y1 - 1 - 1.3]) translate([-7.2, wall + y - 1.2, rim_z - 1]) cube([14.4, 2.4, lid_t + 2]);
        // USB-C openings carried through the back
        for (x = [chg_x, esp_x]) translate([x - usb_w / 2, -1, rim_z - 1]) cube([usb_w, wall + 1 + fit, lid_t + 2]);
        // a small heart on the back
        translate([0, wall + strap_y0 - 6, depth - 0.5]) linear_extrude(1) heart2d();
    }
}

// ---------------- output ----------------
module back_flat() translate([0, 0, depth]) rotate([0, 180, 0]) back_part();   // back face down
module face_assembled() { mask_piece(); nose_piece(); }
if (PART == "front") front_part();
else if (PART == "back") { back_flat(); face_pieces_flat(); }   // everything that prints in black
else if (PART == "back_only") back_flat();
else if (PART == "face") face_assembled();
else if (PART == "plate") { front_part(); translate([out_w + 10, 0, 0]) { back_flat(); face_pieces_flat(); } }
else if (PART == "open") { color("white") front_part(); color("#222") { translate([0, 0, -8]) face_assembled(); translate([0, 0, 25]) back_part(); } }
else { color("white") front_part(); color("#222") { face_assembled(); back_part(); } }
