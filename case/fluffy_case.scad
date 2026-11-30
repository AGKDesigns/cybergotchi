// ============================================================
//  tamagotchi - chunky flat-sided case for a Waveshare ESP32-S3-Touch-LCD-1.28,
//  a 602030 LiPo behind it and a slide switch in the side wall.
//
//  Two shells, split front / back:
//   * front: bezel, glass recess and two hooks at the USB end.
//     The board drops in sitting `slide` high, then pushes down
//     toward the USB port so the PCB edge goes under the hooks.
//   * back: battery bay, switch cradle, and a key at the top that
//     drops in above the PCB (where its groove is) so the board
//     cannot slide back out, and presses the top edge down.
//
//  Coordinates: looking at the screen, x right, y up, origin at
//  the centre of the round glass. z = 0 is the front face, z
//  grows toward the back.
//
//  Board numbers are from Waveshare's drawings (wiki dimension
//  image + the PDF in their 3D zip). All units mm.
// ============================================================

// ---------- helpers (from the Forge library, inlined so this file stands alone) ----------

// Rounded rectangle centred on the origin in both axes.
module rrect_cc(w, h, r) {
    rr = min(r, w / 2 - 0.001, h / 2 - 0.001);
    translate([-w / 2 + rr, -h / 2 + rr]) offset(r = rr) square([w - 2 * rr, h - 2 * rr]);
}

// Prints a warning when a check fails.
module require(condition, message) {
    if (!condition) echo(str("*** WARNING: ", message, " ***"));
}

/* [Part] */
// Which piece to render / export
part = 0;   // [0:Assembly, 1:Front shell, 2:Back shell, 3:Section side, 4:Section top, 5:Frame ring]

/* [Size] */
// Overall width
case_w = 48;         // [44:0.5:60]
// Top edge, measured from the screen centre
case_top = 27;       // [24:0.5:40]
// Bottom edge, measured from the screen centre (negative is below)
case_bot = -24.5;    // [-28:0.5:-23]
// Flat cut across the top-left corner (as you look at the screen)
corner_tl = 5;      // [2:0.5:14]
// Flat cut across the top-right corner
corner_tr = 12;     // [2:0.5:14]
// Flat cut across the bottom-left corner
corner_bl = 10;     // [2:0.5:12]
// Flat cut across the bottom-right corner
corner_br = 5;      // [2:0.5:12]
// Softening where the flats meet. 0 keeps them crisp.
corner_r = 1.0;     // [0:0.25:4]
// Side wall thickness
wall = 2.0;         // [1.2:0.2:3]
// Back wall thickness
back_wall = 1.6;    // [1:0.2:3]
// 45 degree chamfer around the front edge
cf_front = 2.0;     // [0:0.2:3]
// 45 degree chamfer around the back edge
cf_back = 3.5;      // [0:0.5:5]

/* [Board] */
// Cover glass diameter
glass_d = 38.51;
// Cover glass thickness
glass_t = 1.85;
// The glass is not a full circle: at the USB end it runs out at 45 degrees
// to a flat bottom level with the bottom of the circle. Half width of that flat
chin_x = 6.73;
// Corner radius where the 45 degree sides meet the flat
chin_r = 3.0;
// The flex tail and LCD tab below the chin: half width, and how far below the centre
tail_x = 6.9;
tail_y = 21.2;
// Visible area diameter
va_d = 33.40;
// PCB diameter (R18.75)
pcb_d = 37.5;
// Front of glass to back of PCB
stack_t = 5.00;
// PCB thickness (front of glass to back of LCD is 3.58)
pcb_t = 1.42;
// PCB top edge to PCB bottom edge
pcb_h = 39.49;
// Width of the flat USB end of the PCB
tab_w = 25.28;
// Corner radius of the USB end
tab_r = 2.0;
// Glass top edge to the mouth of the USB socket
overall_h = 41.0;
// Tallest part on the back of the PCB, with the battery plug in
comp_h = 4.0;       // [3:0.1:6]

/* [Bezel] */
// How far the frame stands proud of the sunken screen panel
frame_h = 1.2;      // [0:0.2:2.5]
// Width of the frame, outside edge to the sunken panel
frame_w = 5.0;      // [3.5:0.25:6]
// Print the raised frame as its own glue-on ring, so nothing needs supports
frame_split = 1;    // [0:One piece with the front shell, 1:Separate ring]
// Holes for two bits of filament that line the ring up. 1.75 filament: 1.9
pin_d = 1.9;        // [0:0.1:3.2]
// Lip in front of the glass
lip_t = 1.0;        // [0.6:0.2:2]
// How far the window sits outside the visible area
window_margin = 0.6; // [0:0.1:1.5]

/* [Hooks] */
// What holds the USB end of the board. Props: the back shell presses on the PCB edge
// and the USB socket when it closes. Hooks: the old slide-under hooks in the front
// shell (on the second print the PCB would not go under them)
usb_hold = 0;       // [0:Props on the back shell, 1:Slide-under hooks]
// Props: gap left between them and the back of the PCB / USB socket
prop_gap = 0.1;     // [0:0.05:0.4]
// How far each hook reaches over the PCB edge (props use the same strip)
hook_ov = 0.9;      // [0.5:0.1:1.5]
// Inner edge of each hook, from the centre line (clears the USB plug hole)
hook_x0 = 7.0;      // [6:0.2:9]
// Outer edge of each hook
hook_x1 = 11.6;     // [9:0.2:12.5]

/* [USB] */
// Width of the hole for the cable's plug body
plug_w = 13.0;      // [9.5:0.5:15]
// Height of that hole
plug_h = 7.5;       // [3.6:0.5:9]

/* [Battery] */
// Battery length (up/down in the case)
batt_l = 31;
// Battery width
batt_w = 20.5;
// Battery thickness
batt_t = 6;
// Battery centre, up/down
batt_y = 0;         // [-4:0.5:4]
// Battery centre, left/right (negative moves it away from the switch)
batt_x = 0;         // [-4:0.5:2]

/* [Switch] */
// Body length along the slide direction
sw_w = 8.7;
// Body depth (front to back in the case)
sw_d = 4.0;
// Body height, mounting face to the face the lever comes out of
sw_body = 3.8;
// Lever length above the body
sw_lever = 3.8;
// Pin length behind the body
sw_pins = 4.4;
// How far the lever tip sticks out of the case
sw_protrude = 0.8;  // [0.3:0.1:2]
// Lever size along the slide direction
lever_w = 2.0;      // [1:0.1:4]
// Lever size across it
lever_t = 2.0;      // [1:0.1:4]
// Lever travel end to end
lever_travel = 2.2; // [1:0.1:4]
// Where on the right side, up/down from the screen centre
sw_pos = -2;        // [-8:0.5:10]

/* [Accents] */
// Engraved accent lines
accents = 1;        // [0:No, 1:Yes]
// Depth of the lines
groove_d = 0.5;     // [0.2:0.1:0.8]
// Width of the lines
groove_w = 0.8;     // [0.4:0.1:1.6]
// Text engraved on the back. Empty for none.
label = "TMG-01";
// Text height
label_size = 3.6;   // [2:0.2:6]

/* [Keyring] */
// Add a loop at the top
loop = 1;           // [0:No, 1:Yes]
// Loop position along the top edge (negative is left)
loop_x = -8;        // [-14:0.5:8]
// Loop hole diameter
loop_hole = 5.0;    // [3:0.5:8]
// Loop thickness
loop_t = 3.6;       // [2:0.2:6]

/* [Screws] */
// Two screws into heat-set inserts, in opposite corners (top-left, bottom-right)
screws = 1;         // [0:No, 1:Yes]
// Hole for the insert. M2 insert: 3.2
insert_hole = 3.2;  // [2.8:0.1:4.2]
// Depth of that hole: insert length plus about 1
insert_depth = 4.5; // [3:0.5:5.5]
// Clearance hole for the screw thread. M2: 2.4
screw_hole = 2.4;   // [2:0.1:3.4]
// Screw head diameter. M2 cap head: 3.8
head_d = 3.8;       // [3:0.1:6]
// Screw length under the head
screw_len = 10;     // [6:1:12]

/* [Fit] */
// Gap around the glass in its recess
glass_gap = 0.25;   // [0.1:0.05:0.6]
// Gap around the PCB edge
pcb_gap = 0.3;      // [0.1:0.05:0.6]
// Gap between the back shell's tongue and the front shell's wall
fit = 0.15;         // [0:0.05:0.4]
// How proud the snap bumps stand
snap = 0.3;         // [0:0.05:0.6]
// Gap around the switch body and lever
sw_gap = 0.15;      // [0:0.05:0.4]

/* [Hidden] */
$fn = 96;
eps = 0.01;

// ---------- derived ----------
glass_r   = glass_d / 2;
pcb_r     = pcb_d / 2;
front_t   = frame_h + lip_t;                // front face to the front of the glass
plate_t   = front_t + glass_t + 0.1;        // solid front plate
pcb_back  = front_t + stack_t;               // z of the PCB's back face
pcb_front = pcb_back - pcb_t;
pcb_bot   = pcb_r - pcb_h;                  // y of the PCB's bottom edge
usb_mouth = glass_r - overall_h;            // y of the USB socket mouth
usb_h     = 3.2;
hooks     = usb_hold == 1;
slide     = hooks ? hook_ov + 0.2 : 0;      // how far the board slides into the hooks
zp        = pcb_back + 0.15 + 1.35;         // parting plane, flush with the hook tops
batt_z0   = pcb_back + comp_h;              // front face of the battery
depth     = batt_z0 + batt_t + 0.4 + back_wall;
floor_z   = depth - back_wall;              // inside face of the back wall
icf       = max(cf_back - 0.8, 0);          // chamfer inside the back, keeps the wall even
tongue_t  = 1.2;
tongue_h  = 2.0;
sw_z      = floor_z - 1.4 - sw_d / 2;       // centre of the switch body
sw_face   = sw_lever - sw_protrude;         // outside of case to the body's lever face

// Screws: far enough into the corner's flat back face that the head
// recess stays off the back chamfer.
cb_r      = head_d / 2 + 0.3;               // head recess
boss_r    = insert_hole / 2 + 1.6;          // front shell boss
pil_r     = cb_r + 1.2;                     // back shell pillar
scr_m     = cf_back + cb_r;
function scr_e(c) = max(scr_m, (c + scr_m * sqrt(2)) / 2) + 0.05;
screw_pts = [[-case_w / 2 + scr_e(corner_tl), case_top - scr_e(corner_tl)],
             [ case_w / 2 - scr_e(corner_br), case_bot + scr_e(corner_br)]];
screw_out = [[-1, 1], [1, -1]];             // toward the corner
seat_z    = zp + screw_len - 3.5;           // where the head sits

split     = frame_split && frame_h > 0;
// Locating pins sit in the two corners the screws do not use.
pin_pts   = [[ case_w / 2 - corner_tr / 2 - 2.05, case_top - corner_tr / 2 - 2.05],
             [-case_w / 2 + corner_bl / 2 + 2.05, case_bot + corner_bl / 2 + 2.05]];

// The right-hand side is a flat, so a point on it is just a height.
function side_pt(y) = [case_w / 2, y];
flat_lo   = case_bot + corner_br;   // right side
flat_hi   = case_top - corner_tr;
flat_lo_l = case_bot + corner_bl;   // left side
flat_hi_l = case_top - corner_tl;

echo(str("case ", case_w, " wide x ", case_top - case_bot, " tall x ", depth, " deep"));
echo(str("front shell ", zp, " deep, back shell ", depth - zp, " deep"));
echo(str("window dia ", va_d + 2 * window_margin, ", lip over glass edge ", glass_r - va_d / 2 - window_margin));
echo(str("USB mouth sits ", usb_mouth - case_bot, " inside the bottom face"));
echo(str("switch: body face ", sw_face, " in from the outside, lever sticks out ", sw_protrude));
echo(str("switch: pins end ", sw_face + sw_body + sw_pins, " in from the outside, ", side_pt(sw_pos).x - (sw_face + sw_body + sw_pins) - batt_x - batt_w / 2, " from the battery"));
echo(str("battery bay z ", batt_z0, " to ", floor_z, " (battery ", batt_t, ")"));
require(sw_face >= wall, "switch lever shorter than the wall - lower sw_protrude or thin the wall");
require(usb_mouth - case_bot < 3.2, "USB socket is deep - make sure plug_w/plug_h clear your cable's plug body");
require(sw_z - sw_d / 2 > pcb_back + 2.6, "switch body too close to the PCB");
require(side_pt(sw_pos).x - (sw_face + sw_body + sw_pins) > batt_x + batt_w / 2 + 1, "switch pins reach the battery - trim or bend them");
require(pcb_bot - pcb_gap > case_bot + wall, "PCB bottom edge is in the bottom wall");
require(sw_pos - sw_w / 2 - 2 > flat_lo && sw_pos + sw_w / 2 + 2 < flat_hi, "switch runs off the flat side into a corner");
require(case_w / 2 - frame_w > va_d / 2 + window_margin + 0.6, "frame_w leaves no room for the window");
require((case_w / 2 + case_top - max(corner_tl, corner_tr)) / sqrt(2) - wall - fit - 1.2 > pcb_d / 2 + 0.3, "top corner cut reaches the PCB - reduce it");
require(case_w / 2 - case_bot - max(corner_bl, corner_br) - wall * sqrt(2) > tab_w / 2 - pcb_bot + (tab_r + pcb_gap) * (sqrt(2) - 2) + 0.3, "bottom corner cut reaches the USB end of the PCB - reduce it");
if (screws) {
    echo(str("screws at ", screw_pts, ", head sits ", depth - seat_z, " below the back face"));
    require(depth - seat_z >= 1.5 && seat_z - zp >= 2, "screw_len puts the head too near the back face or the seam");
    require(zp - insert_depth - frame_h >= 1.2, "insert hole comes too close to the front face");
}
require(back_wall - groove_d >= 0.8 && wall - groove_d >= 1.2, "accent lines leave the wall thin - reduce groove_d");

// ---------- 2D ----------

// Outline: a rectangle with a flat cut across each corner.
module outline2d(o = 0) {
    a = case_w / 2;
    offset(delta = o)
        offset(r = corner_r) offset(delta = -corner_r)
            polygon([[a - corner_br, case_bot], [a, case_bot + corner_br],
                     [a, case_top - corner_tr], [a - corner_tr, case_top],
                     [-a + corner_tl, case_top], [-a, case_top - corner_tl],
                     [-a, case_bot + corner_bl], [-a + corner_bl, case_bot]]);
}

// Cover glass outline: round, with a flat-bottomed chin at the USB end.
module glass2d() {
    hull() {
        circle(r = glass_r);
        for (s = [-1, 1]) translate([s * chin_x, -glass_r + chin_r]) circle(r = chin_r);
    }
}

// PCB outline: the round part plus the squared-off USB end.
module pcb2d() {
    hull() {
        circle(r = pcb_r);
        for (s = [-1, 1])
            translate([s * (tab_w / 2 - tab_r), pcb_bot + tab_r]) circle(r = tab_r);
    }
}

// The area the PCB sweeps going from "dropped in" to "pushed home".
module pcb_sweep2d(gap) {
    hull() {
        offset(r = gap) pcb2d();
        translate([0, slide]) offset(r = gap) pcb2d();
    }
}

module sector2d(r0, r1, half_ang) {
    intersection() {
        difference() { circle(r = r1); circle(r = r0); }
        polygon([[0, 0],
                 [-2 * r1 * sin(half_ang), 2 * r1 * cos(half_ang)],
                 [ 2 * r1 * sin(half_ang), 2 * r1 * cos(half_ang)]]);
    }
}

// ---------- shared 3D ----------

module slice(z, o) { translate([0, 0, z]) linear_extrude(eps) outline2d(o); }

// The whole case as one solid, chamfered front and back.
module body() {
    hull() {
        slice(0, -cf_front);
        slice(cf_front, 0);
        slice(depth - cf_back, 0);
        slice(depth - eps, -cf_back);
    }
}

module zslab(z0, z1) { translate([-100, -100, z0]) cube([200, 200, z1 - z0]); }

// Local frame on the side wall: +x points out of the case, +y runs
// up along the wall, origin on the outside face. y is the height
// from the screen centre; s = -1 puts it on the left.
module at_side(y, s = 1) {
    if (s < 0) mirror([1, 0, 0]) translate(side_pt(y)) children();
    else translate(side_pt(y)) children();
}

// The three places the shells snap together.
module snap_sites() {
    at_side(flat_hi - 5, 1) children();
    at_side(2, -1) children();
    translate([0, case_top]) rotate(90) children();
}

// Hole for the cable's plug body, through the bottom wall.
module plug_hole() {
    translate([0, pcb_bot + pcb_gap, pcb_back + usb_h / 2])
        rotate([90, 0, 0])
            linear_extrude(20) rrect_cc(plug_w, plug_h, min(plug_h / 2 - 0.2, 3));
}

// ---------- screws ----------

module screw_sites() {
    if (screws) for (i = [0, 1]) translate(screw_pts[i]) { $out = screw_out[i]; children(); }
}

// A round post run out into the corner so it is part of the wall.
module corner_post(r, z0, z1) {
    hull() {
        translate([0, 0, z0]) cylinder(r = r, h = z1 - z0);
        translate([$out[0] * 5, $out[1] * 5, z0]) cylinder(r = r, h = z1 - z0);
    }
}

// ---------- front shell ----------

module hook_blocks() {
    for (s = [0, 1]) mirror([s, 0, 0])
        translate([hook_x0, case_bot + wall - 0.5, plate_t - eps])
            cube([hook_x1 - hook_x0, (pcb_bot + hook_ov) - (case_bot + wall - 0.5), zp - plate_t + eps]);
}

module key_loop() {
    lr = loop_hole / 2 + 2.4;
    // eight-sided to match the body, flats square to the axes
    module lug(r, h) { rotate(22.5) cylinder(r = r / cos(22.5), h = h, $fn = 8); }
    translate([loop_x, case_top + loop_hole / 2 - 0.4, 0])
        difference() {
            hull() {
                lug(lr - 0.6, eps);
                translate([0, 0, 0.6]) lug(lr, loop_t - 1.2);
                translate([0, 0, loop_t - eps]) lug(lr - 0.6, eps);
                translate([-lr, -lr - 2, 0.6]) cube([2 * lr, eps, loop_t - 1.2]);
            }
            translate([0, 0, -1]) cylinder(r = loop_hole / 2, h = loop_t + 2);
        }
}

// ---------- accent lines ----------

// A line through a list of points, round-ended.
module trace2d(pts, w = groove_w) {
    for (i = [0 : len(pts) - 2])
        hull() { translate(pts[i]) circle(d = w, $fn = 16); translate(pts[i + 1]) circle(d = w, $fn = 16); }
}

// A groove right round the outside, between two depths.
module belt(z0) {
    translate([0, 0, z0]) linear_extrude(groove_w)
        difference() { outline2d(2); outline2d(-groove_d); }
}

// Short cuts across the frame, in the local side frame.
module frame_tick(len = frame_w) {
    translate([-len, -groove_w / 2, -1]) cube([len + 1, groove_w, 1 + groove_d]);
}

module front_accents() {
    // line round the side, just behind the front chamfer
    belt(cf_front + 1.0);
    // ticks across the frame: three low on the left, two on the big corner
    for (i = [0 : 2]) at_side(flat_lo_l + 3 + i * 2.2, -1) frame_tick();
    for (d = [-2.5, 2.5])
        translate([case_w / 2 - corner_tr / 2, case_top - corner_tr / 2]) rotate(45)
            translate([0, d]) frame_tick(frame_w + 1.5);
    at_side(flat_lo + 4) frame_tick();
}

module back_accents() {
    a = case_w / 2;
    // line round the side
    belt(zp + 2.2);
    // on the back face. x here is as seen from the FRONT, so from
    // behind everything is mirrored - hence the mirror on the text.
    translate([0, 0, depth - groove_d]) linear_extrude(groove_d + 1) {
        // two traces that jog and end in pads
        trace2d([[-a + 4.5, -5], [-5, -5], [3, 3], [a - 9, 3]]);
        translate([a - 9, 3]) circle(r = 1.5, $fn = 24);
        trace2d([[-a + 4.5, -8], [-3.8, -8], [4.2, 0], [9, 0]]);
        translate([9, 0]) circle(r = 1.2, $fn = 24);
        // slashes in the corner
        for (i = [0 : 2]) trace2d([[4 + i * 3.2, case_bot + 5.5], [7 + i * 3.2, case_bot + 10.5]], groove_w * 1.6);
        // bracket round the label
        trace2d([[-a + 5.5, case_top - 10], [-a + 5.5, case_top - 16], [a - corner_tr - 2, case_top - 16]]);
        if (label != "")
            translate([-a + 7.5, case_top - 14.1]) mirror([1, 0, 0])
                text(label, size = label_size, halign = "right", font = "Liberation Sans:style=Bold");
    }
}

// The shell and the frame as one solid. front_shell() and
// frame_ring() are this cut at the back of the frame.
module front_whole() {
    difference() {
        union() {
            difference() {
                union() {
                    intersection() { body(); zslab(0, zp); }
                    // with a separate ring the loop belongs to the shell
                    if (loop) translate([0, 0, split ? frame_h : 0]) key_loop();
                }
                // inside, above the front plate
                translate([0, 0, plate_t]) linear_extrude(zp) outline2d(-wall);
            }
            intersection() {
                body();
                union() { if (hooks) hook_blocks(); screw_sites() corner_post(boss_r, plate_t - eps, zp); }
            }
        }
        // holes for the heat-set inserts
        screw_sites() {
            translate([0, 0, zp - insert_depth]) cylinder(d = insert_hole, h = insert_depth + 1, $fn = 32);
            translate([0, 0, zp - 0.4]) cylinder(d1 = insert_hole, d2 = insert_hole + 0.9, h = 0.4 + eps, $fn = 32);
        }
        // window, bevelled toward the outside
        translate([0, 0, frame_h - eps])
            cylinder(r1 = va_d / 2 + window_margin + 0.6, r2 = va_d / 2 + window_margin, h = 0.6 + eps);
        // sunken panel inside the frame, sides sloped at 45
        if (frame_h > 0) hull() {
            slice(-eps, -frame_w + frame_h);
            slice(frame_h - eps, -frame_w);
        }
        translate([0, 0, -1]) cylinder(r = va_d / 2 + window_margin, h = plate_t + 2);
        // glass recess, long enough for the slide
        translate([0, 0, front_t]) linear_extrude(plate_t)
            hull() {
                offset(r = glass_gap) glass2d();
                translate([0, slide]) offset(r = glass_gap) glass2d();
            }
        // relief for the flex tail that leaves the back of the glass at the chin
        translate([-tail_x, -tail_y - 0.4, plate_t - 0.8]) cube([2 * tail_x, tail_y, 2]);
        // room for the PCB under the hooks
        translate([0, 0, plate_t - eps]) linear_extrude(pcb_back + 0.15 - plate_t) pcb_sweep2d(pcb_gap);
        plug_hole();
        // grooves the back shell's bumps click into
        if (snap > 0) snap_sites()
            translate([-wall - 0.2, 0, zp - tongue_h / 2])
                rotate([90, 0, 0]) cylinder(r = snap + 0.25, h = 7, center = true, $fn = 24);
        if (accents) front_accents();
        // blind holes for the filament pins, across the glue joint
        if (split && pin_d > 0) for (p = pin_pts)
            translate([p[0], p[1], frame_h - 0.7]) cylinder(d = pin_d, h = 2.7, $fn = 24);
    }
}

module front_shell() {
    if (split) intersection() { front_whole(); zslab(frame_h, zp + 20); }
    else front_whole();
}

module frame_ring() {
    // the panel cut stops eps short of frame_h (so the shell's face stays
    // flat); carry it on through the ring or a 0.01 film is left behind
    if (split) difference() {
        // stops a hair short of frame_h: the keyring loop starts exactly
        // there and would otherwise leave a zero-thickness ghost in the ring
        intersection() { front_whole(); zslab(-1, frame_h - 0.002); }
        translate([0, 0, frame_h - 0.5]) linear_extrude(1.5) outline2d(-frame_w);
    }
}

// ---------- back shell ----------

module tongue() {
    difference() {
        union() {
            // the part that goes inside the front shell
            translate([0, 0, zp - tongue_h]) linear_extrude(tongue_h + eps)
                difference() { outline2d(-wall - fit); outline2d(-wall - fit - tongue_t); }
            // rooted in the back shell's wall, tapered so it prints
            difference() {
                translate([0, 0, zp]) linear_extrude(1 + tongue_t + fit)
                    difference() { outline2d(-wall + eps); outline2d(-wall - fit - tongue_t); }
                hull() {
                    slice(zp + 1, -wall - fit - tongue_t);
                    slice(zp + 1 + tongue_t + fit + eps, -wall);
                }
            }
            // snap bumps
            if (snap > 0) snap_sites()
                translate([-wall - fit - 0.2, 0, zp - tongue_h / 2])
                    rotate([90, 0, 0]) cylinder(r = snap + 0.2, h = 6, center = true, $fn = 24);
        }
        // nothing behind the bumps but tongue
        translate([0, 0, zp - tongue_h - 1]) linear_extrude(tongue_h + 1) outline2d(-wall - fit - tongue_t);
        // clear of the hooks and the plug hole at the USB end
        translate([-(hook_x1 + 1.5), case_bot - 1, 0]) cube([2 * (hook_x1 + 1.5), 9, zp + eps]);
        // clear of the screw bosses in the front shell
        screw_sites() corner_post(boss_r + 0.3, 0, zp - eps);
        // clear of the PCB corners
        translate([0, 0, 0]) linear_extrude(pcb_back + 0.3) pcb_sweep2d(pcb_gap + 0.1);
    }
}

// The key that drops in above the PCB's top edge, plus the step
// that holds that edge down.
module top_key() {
    key_r0 = pcb_r + 0.2;
    key_r1 = key_r0 + 1.4;
    // stops the board sliding back up
    translate([0, 0, plate_t + 0.4]) linear_extrude(floor_z - plate_t)
        sector2d(key_r0, key_r1, 18);
    // sits on the back of the PCB edge
    translate([0, 0, pcb_back + 0.1]) linear_extrude(floor_z - pcb_back)
        sector2d(pcb_r - 1.1, key_r0 + eps, 18);
    // brace back to the top wall
    // (inside the front shell it stops short of that shell's wall)
    intersection() {
        translate([-1.2, key_r1 - 0.5, zp - tongue_h]) cube([2.4, case_top - key_r1, depth]);
        union() {
            zslab(zp, depth);
            linear_extrude(zp + eps) outline2d(-wall - fit);
        }
    }
}

// Props that hold the USB end of the board against the front when the
// back closes: two fingers on the PCB edge either side of the socket
// (the strip the hooks used to cover) and a pad on the socket's back.
module usb_props() {
    z_pcb = pcb_back + prop_gap;
    z_usb = pcb_back + usb_h + prop_gap;
    y_in  = case_bot + wall + fit;          // inside the front shell's wall
    for (s = [0, 1]) mirror([s, 0, 0]) {
        translate([hook_x0, y_in, z_pcb])
            cube([hook_x1 - hook_x0, pcb_bot + hook_ov - y_in, depth]);
    }
    // the pad starts just inside the plug hole and stops short of the battery
    translate([-3.5, pcb_bot + pcb_gap + 0.4, z_usb])
        cube([7, (batt_y - batt_l / 2 - 0.5) - (pcb_bot + pcb_gap + 0.4), depth]);
}

module switch_adds() {
    at_side(sw_pos) {
        // thickened wall the body seats against
        translate([-sw_face, -sw_w / 2 - 2, sw_z - sw_d / 2 - 1.2])
            cube([sw_face - 0.5, sw_w + 4, depth]);
        // cheeks either side of the body
        for (s = [-1, 1])
            translate([-sw_face - sw_body, s * (sw_w / 2 + sw_gap + 0.6) - 0.6, sw_z - sw_d / 2])
                cube([sw_body + eps, 1.2, depth]);
        // shelf under the body
        translate([-sw_face - sw_body, -sw_w / 2 - sw_gap - 0.6, sw_z + sw_d / 2 + sw_gap])
            cube([sw_body + eps, sw_w + 2 * sw_gap + 1.2, depth]);
    }
}

module switch_cuts() {
    slot_l = lever_w + lever_travel + 2 * sw_gap + 0.3;
    slot_h = lever_t + 2 * sw_gap + 0.2;
    at_side(sw_pos) {
        // lever slot
        translate([-sw_face - 1, -slot_l / 2, sw_z - slot_h / 2]) cube([sw_face + 3, slot_l, slot_h]);
        // the body itself, and the path it takes going in from inside
        translate([-sw_face - sw_body - sw_lever - 1, -sw_w / 2 - sw_gap, sw_z - sw_d / 2 - 0.3])
            cube([sw_body + sw_lever + 1, sw_w + 2 * sw_gap, sw_d + sw_gap + 0.3]);
    }
}

module battery_rails() {
    rail_h = 3.5;
    // left rail (the switch side stays open)
    translate([batt_x - batt_w / 2 - 0.3 - 1.2, batt_y - 8, floor_z - rail_h]) cube([1.2, 16, rail_h + 1]);
    // end stop at the USB end
    translate([batt_x - 4, batt_y - batt_l / 2 - 0.3 - 1.2, floor_z - rail_h]) cube([8, 1.2, rail_h + 1]);
}

module back_shell() {
    difference() {
        union() {
            difference() {
                intersection() { body(); zslab(zp, depth); }
                hull() {
                    slice(zp - 1, -wall);
                    slice(floor_z - icf, -wall);
                    slice(floor_z - eps, -wall - icf);
                }
            }
            intersection() {
                body();
                union() {
                    tongue(); top_key(); switch_adds(); battery_rails();
                    if (!hooks) usb_props();
                    screw_sites() corner_post(pil_r, zp, depth);
                }
            }
        }
        plug_hole();
        switch_cuts();
        // screws: thread hole, and a recess for the head
        screw_sites() {
            translate([0, 0, zp - 1]) cylinder(d = screw_hole, h = depth, $fn = 32);
            translate([0, 0, seat_z]) cylinder(r = cb_r, h = depth, $fn = 48);
        }
        // fingernail slot on the left of the seam
        at_side(flat_lo_l + 6, -1) translate([-1.0, -4, zp - eps]) cube([2, 8, 1.0]);
        if (accents) back_accents();
    }
}

// ---------- the parts that go inside (preview only) ----------

module board() {
    color("#101014") translate([0, 0, front_t]) linear_extrude(glass_t) glass2d();
    color("#3a3a40") translate([0, 0, front_t + glass_t]) cylinder(r = 35.67 / 2, h = stack_t - glass_t - pcb_t);
    color("#1f4fa8") translate([0, 0, pcb_front]) linear_extrude(pcb_t) pcb2d();
    color("#c8c8c8") translate([-4.47, usb_mouth, pcb_back]) cube([8.94, 7.35, usb_h]);
    // battery socket: on the right from behind, so -x from the front
    color("#f0f0e8") translate([-17, -3, pcb_back]) cube([5, 6, 3.4]);
    // BOOT and RESET
    color("#e0d8c0") for (s = [-1, 1]) translate([s * 10.95 - 2, 32.35 + usb_mouth - 1.5, pcb_back]) cube([4, 3, 2.5]);
}

module battery() {
    color("#b8b8c0") translate([batt_x - batt_w / 2, batt_y - batt_l / 2, batt_z0 + 0.2]) cube([batt_w, batt_l, batt_t]);
}

module switch_part() {
    at_side(sw_pos) {
        color("#d0d0d0") translate([-sw_face - sw_body, -sw_w / 2, sw_z - sw_d / 2]) cube([sw_body, sw_w, sw_d]);
        color("#202020") translate([-sw_face, lever_travel / 2 - lever_w / 2, sw_z - lever_t / 2]) cube([sw_lever, lever_w, lever_t]);
        color("#a0a0a0") for (i = [-1, 0, 1])
            translate([-sw_face - sw_body - sw_pins, i * 2.5 - 0.3, sw_z - 0.2]) cube([sw_pins, 0.6, 0.4]);
    }
}

module innards() { board(); battery(); switch_part(); }

module assembly() {
    color("#ff7a2f") front_shell();
    color("#23262d") frame_ring();
    color("#f2efe6") back_shell();
    innards();
}

// ---------- dispatch ----------

// The model is built screen-down (z = 0 is the front face, which is
// how the front shell prints), and with z running away from you a
// plain x/y/z frame comes out mirrored. handed() puts that right, so
// that "right" in the parameters really is right as you look at the
// screen. Views for looking at are also turned over, screen up.
module handed() { mirror([1, 0, 0]) children(); }
module screen_up() { translate([0, 0, depth]) rotate([0, 180, 0]) children(); }

if (part == 0) {
    screen_up() handed() assembly();
} else if (part == 1) {
    translate([0, 0, split ? -frame_h : 0]) handed() front_shell();   // prints face down
} else if (part == 2) {
    translate([0, 0, depth]) rotate([0, 180, 0]) handed() back_shell();   // back on the bed
} else if (part == 5) {
    translate([0, 0, frame_h]) rotate([0, 180, 0]) handed() frame_ring();   // glue face on the bed
} else if (part == 3) {
    screen_up() handed() difference() { assembly(); translate([0, -100, -50]) cube([200, 200, 200]); }
} else if (part == 4) {
    screen_up() handed() difference() { assembly(); translate([-100, side_pt(sw_pos).y, -50]) cube([200, 200, 200]); }
}
