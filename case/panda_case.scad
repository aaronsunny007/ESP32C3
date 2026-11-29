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
PART    = "both";   // "front", "back" (each laid flat for printing), "plate" (both side by side in one file,
                    // for services that take one file), "both" (assembled), "open" (exploded view)

$fn = 64;
fit = 0.25;         // clearance between the two parts (0.2-0.3 suits most print services)

is13 = DISPLAY == "1.3";

// ---------------- the screen module (MEASURE) ----------------
pcb        = is13 ? [35.4, 33.5] : [27.3, 27.8];   // board width x height (pins along the top)
glass      = is13 ? [34.5, 23.0] : [26.7, 19.3];   // the glass panel on the front
glass_top  = is13 ? 4.6 : 4.3;    // board top edge (pin side) down to the top edge of the glass
aa         = is13 ? [29.4, 14.7] : [21.7, 10.9];   // the lit area (128 x 64 pixels)
aa_top     = is13 ? 2.2 : 1.9;    // top edge of the glass down to the first row of pixels
oled_gap   = is13 ? 1.0 : 0.6;    // board top edge to the inside of the case top

// ---------------- other parts (MEASURE) ----------------
esp   = [18.0, 22.5];   // ESP32-C3 SuperMini, USB-C on a short edge
chg   = [17.3, 28.0];   // TP4056 Type-C charger board
ttp   = [15.0, 11.0];   // TTP223 touch board
batt  = [20.0, 42.0];   // 602040 LiPo seen from the front (6 mm thick), with its little circuit board
sw_y  = 20;             // height of the slide switch (from the inside bottom)
buzz_d = 12;            // piezo buzzer disc diameter (glued inside the left wall, seen from the front)
buzz_y = 30.5;          // its centre: height from the inside bottom...
buzz_z = 8.8;           // ...and distance from the front face (clear of the back's lip)

// ---------------- the case ----------------
in_w   = is13 ? 43 : 38.5;   // inside width
in_h   = is13 ? 50 : 44;     // inside height
wall   = 1.6;                // side walls
front  = 1.8;                // front wall (the touch pad senses through it)
lid_t  = 1.6;                // back plate
rim_z  = 17;                 // front face to the back plate: screen 5 + battery 6.3 + boards 5 + 0.7 spare
r_top  = 9;                  // outside corner radius at the top (round panda head)...
r_bot  = 4;                  // ...and the bottom (flatter, so the boards fit in the corners)
out_w  = in_w + 2 * wall;
out_h  = in_h + 2 * wall;
depth  = rim_z + lid_t;

ear_r  = 8;
ear_x  = out_w / 2 - 6.5;
ear_y  = out_h - 1.5;
ear_z0 = 4;                  // ears start this far behind the front face
inner_ear_r = 4.4;           // the dimple in each ear (paint it pink or grey, or leave it)

// hugging arms: black lobes on the lower sides, part of the back like the ears
arm_r  = [4.2, 6.5];         // half-width and half-height of each arm
arm_y  = 12;                 // centre height (from the outside bottom)
arm_tilt = 25;               // degrees the tops lean in towards the body
arm_z0 = 3;                  // arms start this far behind the front face
tail_r = is13 ? 3.2 : 2.6;  // a round tail poking out of the bottom of the back

usb_z0 = 9.3;                // USB-C openings run from here to the back
usb_w  = 13;                 // wide enough for the plug's plastic body, not just the socket
chg_x  = -(in_w / 2 - 0.6 - chg[0] / 2);  // charger on the right (seen from the front), below the switch
esp_x  =  (in_w / 2 - 0.6 - esp[0] / 2);  // ESP32 on the left
board_y0 = 1.0;              // boards' USB edge, from the inside bottom (the socket sticks out a little)
ttp_cy = 7.5;                // touch pad centre, from the inside bottom
lip_from = max(board_y0 + chg[1], board_y0 + esp[1]) + 1;  // side lips only above the boards
strap_y1 = in_h - fit - 1.2 - 0.4;
strap_y0 = strap_y1 - 12;

// ---- sanity checks: everything fits inside the rounded corners ----
function inside(p, w, h, rt, rb) =
    let(x = abs(p[0]), y = p[1])
    y < 0 || y > h ? false :
    y > h - rt ? x <= w / 2 - rt + sqrt(max(0, rt * rt - pow(y - (h - rt), 2))) :
    y < rb     ? x <= w / 2 - rb + sqrt(max(0, rb * rb - pow(rb - y, 2))) :
    x <= w / 2;
function in_case(p) = inside(p, in_w, in_h, r_top - wall, r_bot - wall);
assert(in_case([pcb[0] / 2, in_h - oled_gap]), "screen board hits the top corners");
assert(in_case([pcb[0] / 2, in_h - oled_gap - pcb[1]]), "screen board too tall");
assert(in_h - oled_gap - pcb[1] > ttp_cy + ttp[1] / 2 + 1, "screen board overlaps the touch pad");
assert(in_case([batt[0] / 2, batt[1] + 1]) && batt[1] + 1 < in_h, "battery too long");
assert(in_case([chg_x - chg[0] / 2, board_y0]) && in_case([esp_x + esp[0] / 2, board_y0]), "boards hit the bottom corners");
assert(chg_x + chg[0] / 2 < esp_x - esp[0] / 2 - 0.8, "boards overlap");
assert(strap_y0 > lip_from - 1, "strap channel overlaps the boards");
assert(buzz_y - buzz_d / 2 > board_y0 + esp[1] && buzz_y + buzz_d / 2 < in_h - (r_top - wall), "buzzer disc off the flat part of the wall");
assert(arm_y + arm_r[1] < wall + sw_y - 3, "the arm covers the slide switch");
assert(arm_y + arm_r[1] < wall + buzz_y - buzz_d / 2, "the arm covers the sound grille");
assert(esp_x - usb_w / 2 > tail_r + 0.3 && -(chg_x + usb_w / 2) > tail_r + 0.3, "the tail is in the way of a USB plug");
assert(buzz_z - buzz_d / 2 >= front - 0.2 && buzz_z + buzz_d / 2 < rim_z - 2, "buzzer disc hits the front or the back's lip");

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
module arm2d(s) translate([s * (out_w / 2 + 0.3), arm_y]) rotate(s * arm_tilt) scale(arm_r) circle(r = 1);
module leaf2d(len, wid) hull() { circle(r = wid / 2); translate([len, 0]) circle(r = 0.15); }
module bamboo2d() {            // a bamboo stalk with three nodes and two leaves, about 12 x 13 mm
    for (y = [-6, -1.6, 2.8]) translate([-1.1, y]) square([2.2, 4]);   // stalk sections, gaps = nodes
    translate([1.0, 4.2]) rotate(35) leaf2d(7, 2.4);
    translate([-1.0, 1.0]) rotate(160) leaf2d(6, 2.1);
}

// ---------------- front: the white body ----------------
aa_cy  = wall + in_h - oled_gap - glass_top - aa_top - aa[1] / 2;
gl_top = wall + in_h - oled_gap - glass_top;

module front_part() {
    difference() {
        rounded_solid(0, rim_z, 2.0, 0) outline2d();
        // the inside
        translate([0, 0, front]) linear_extrude(rim_z) inner2d();
        // the screen: a pocket the glass sits in (1 mm deep), and the window, bevelled outwards
        translate([-glass[0] / 2 - 0.2, gl_top - glass[1] - 0.2, front - 1.0]) cube([glass[0] + 0.4, glass[1] + 0.4, 2]);
        translate([0, aa_cy, 0]) hull() {
            translate([0, 0, -0.01]) linear_extrude(0.01) offset(r = 1.0) square(aa + [2.0, 2.0], center = true);
            translate([0, 0, front - 1.0]) linear_extrude(0.02) offset(r = 0.6) square(aa + [1.2, 1.2], center = true);
        }
        // the touch spot: a paw pressed 0.5 mm into the front, the touch board in a 0.4 mm
        // pocket behind it (1.3 mm of plastic left, plenty for the TTP223)
        translate([0, wall + ttp_cy, -0.01]) linear_extrude(0.51) paw2d();
        translate([-ttp[0] / 2 - 0.3, wall + ttp_cy - ttp[1] / 2 - 0.3, front - 0.4]) cube([ttp[0] + 0.6, ttp[1] + 0.6, 1]);
        // USB-C openings in the bottom (charger and ESP32), open to the back
        for (x = [chg_x, esp_x]) translate([x - usb_w / 2, -1, usb_z0]) cube([usb_w, wall + 4, rim_z]);
        // blush cheeks: two shallow ovals below the screen's corners (colour them pink)
        for (s = [-1, 1]) translate([s * (aa[0] / 2 - 1.5), gl_top - glass[1] - 0.2 - 3.4, -0.01])
            linear_extrude(0.41) scale([3.4, 2.1]) circle(r = 1);
        // a little lightning bolt next to the charging opening
        translate([chg_x - usb_w / 2 - 3, 0.4, usb_z0 + 3.5]) rotate([90, 0, 0]) linear_extrude(1) scale(0.8) bolt2d();
        // sound grille: a paw print cut through the left wall (seen from the front), over
        // the buzzer disc. Toes point up.
        translate([out_w / 2 - wall - 1, wall + buzz_y, buzz_z]) rotate([0, 90, 0])
            linear_extrude(wall + 2) scale(0.72) paw2d();
        // slide switch lever slot, right-hand side seen from the front
        translate([-out_w / 2 - 1, wall + sw_y - 2.6, 8.5 - 1.2]) cube([wall + 2, 5.2, 2.4]);
        // grooves the back's snap bumps click into
        for (s = [-1, 1]) translate([s * in_w / 2, wall + (lip_from + in_h) / 2 - 3.5, rim_z - 1.0]) rotate([-90, 0, 0]) cylinder(r = 0.7, h = 7, $fn = 24);
    }
    // three nubs that hold the buzzer disc in place over the grille (glue round its edge)
    for (p = [[buzz_d / 2 + 0.9, 0], [-(buzz_d / 2 + 0.9), 0], [0, -(buzz_d / 2 + 0.9)]])
        translate([in_w / 2 - 1.0, wall + buzz_y + p[0], buzz_z + p[1]]) rotate([0, 90, 0]) cylinder(r = 0.8, h = 1.01, $fn = 16);
    // two ribs holding the slide switch (glue it between them)
    for (dy = [-5.1, 5.1 - 1.2]) translate([-in_w / 2 - 0.01, wall + sw_y + dy, 5.6]) cube([2.5, 1.2, 6.2]);
}

// ---------------- back: the black back with the ears ----------------
module back_part() {
    difference() {
        union() {
            // back plate (head outline plus the ears)
            rounded_solid(rim_z, depth, 0, 1.0) outline2d();
            for (s = [-1, 1]) translate([s * ear_x, ear_y, 0]) rounded_solid(rim_z, depth, 0, 1.0) circle(r = ear_r);
            for (s = [-1, 1]) rounded_solid(rim_z, depth, 0, 1.0) arm2d(s);
            translate([0, 0, 0]) rounded_solid(rim_z, depth, 0, 1.0) translate([0, 0.2]) circle(r = tail_r);
            // the ears and arms reach forward round the head; the tail sticks out at the bottom
            difference() {
                union() {
                    for (s = [-1, 1]) translate([s * ear_x, ear_y, 0]) rounded_solid(ear_z0, rim_z + 0.01, 1.5, 0) circle(r = ear_r);
                    for (s = [-1, 1]) rounded_solid(arm_z0, rim_z + 0.01, 1.5, 0) arm2d(s);
                    rounded_solid(rim_z - 4, rim_z + 0.01, 1.5, 0) translate([0, 0.2]) circle(r = tail_r);
                }
                translate([0, 0, -1]) linear_extrude(rim_z + 1) offset(r = fit) outline2d();
            }
            // lip that slips inside the body: along the top and down the sides above the boards
            translate([0, 0, rim_z - 2]) linear_extrude(2.01) intersection() {
                difference() { inner2d(-fit); inner2d(-fit - 1.2); }
                translate([-out_w, wall + lip_from]) square([2 * out_w, out_h]);
            }
            // snap bumps on the side lips
            for (s = [-1, 1]) translate([s * (in_w / 2 - fit - 0.25), wall + (lip_from + in_h) / 2 - 3, rim_z - 1.0]) rotate([-90, 0, 0]) cylinder(r = 0.6, h = 6, $fn = 24);
            // box behind the strap slots
            translate([-9.4, wall + strap_y0, rim_z - 2.6]) cube([18.8, strap_y1 - strap_y0, 2.61]);
            // stops along the top edge of each board
            for (b = [[chg_x, chg], [esp_x, esp]]) translate([b[0] - b[1][0] / 2 + 2, wall + board_y0 + b[1][1] + 0.4, rim_z - 1.2]) cube([b[1][0] - 4, 0.8, 1.21]);
        }
        // badge clip strap: in one slot, along the channel, out of the other
        translate([-7.4, wall + strap_y0 + 1, rim_z - 1.4]) cube([14.8, strap_y1 - strap_y0 - 2, 1.41]);
        for (y = [strap_y0 + 1 + 1.3, strap_y1 - 1 - 1.3]) translate([-7.2, wall + y - 1.2, rim_z - 1]) cube([14.4, 2.4, lid_t + 2]);
        // USB-C openings carried through the back
        for (x = [chg_x, esp_x]) translate([x - usb_w / 2, -1, rim_z - 1]) cube([usb_w, wall + 1 + fit, lid_t + 2]);
        // a bamboo sprig pressed into the back
        translate([0, wall + strap_y0 - 8, depth - 0.5]) linear_extrude(1) bamboo2d();
        // inner ears: a round dimple in the front of each ear
        for (s = [-1, 1]) translate([s * ear_x, ear_y + 1.6, ear_z0 - 1]) cylinder(r = inner_ear_r, h = 1.6);
    }
}

// ---------------- output ----------------
if (PART == "front") front_part();
else if (PART == "back") translate([0, 0, depth]) rotate([0, 180, 0]) back_part();   // back face down
else if (PART == "plate") { front_part(); translate([out_w + 10, 0, depth]) rotate([0, 180, 0]) back_part(); }
else if (PART == "open") { color("white") front_part(); color("#222") translate([0, 0, 25]) back_part(); }
else { color("white") front_part(); color("#222") back_part(); }
