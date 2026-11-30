# The case

![The assembled case](../docs/case_render.png)

Three printed parts held by two M2 screws: a **front shell**, a **back shell**
and a **frame ring** that is glued to the front. 48 × 51.5 × 19.2 mm plus the
keyring loop.

- `fluffy_case.scad` - the parametric source (OpenSCAD 2021.01 or newer). Every
  size is a parameter at the top: fit, clearances, screws, switch position,
  accent lines, label text.
- `stl/` - ready-to-print exports of the three parts.

To export a part yourself, set `part` (1 front shell, 2 back shell,
5 frame ring; 0 shows the whole assembly):

```
openscad -o front.stl -D part=1 fluffy_case.scad
```

## Printing

- No supports anywhere. 0.2 mm layers, 2 walls, 20% infill is fine.
- **Front shell**: face down, as exported.
- **Frame ring**: glue face down, as exported.
- **Back shell**: back face down, as exported.
- Seam too tight or too loose: `fit` (0.15) and `snap` (0.3).

## Assembly

1. **Inserts.** Press an M2 insert into each of the two bosses in the front
   shell with the iron at 200–220 °C. Let it sink in under its own weight over
   3–5 seconds and stop just short of flush. Pushing hard, or going too hot,
   squeezes plastic up into the thread.
2. **Frame ring.** Put a short piece of 1.75 mm filament in each of the two
   pin holes, then glue the ring onto the front shell.
3. **Check the battery polarity first.** LiPo plugs are not wired the same
   way by every seller, and the plug fits the socket either way round. Find
   which pin of the board's battery socket is **+** (look for marks by the
   socket, or check Waveshare's schematic) and make sure the **red** wire
   will land on it. If it's the wrong way round, don't
   plug it in: lift each tiny tab on the plug with a pin, pull the two wires
   out, swap them and push them back until they click. Plugged in backwards,
   the battery can get hot and the board can be damaged. If anything gets
   warm or smells, unplug or switch off straight away.
4. **Switch.** Cut the battery's **red** lead only (never both at once: the
   cutters would short the cell). Battery side to the switch's **middle** pin,
   board side to one **outer** pin; trim the unused pin. Heat-shrink both joints.
5. **Board.** Front shell face down, drop the board straight in, glass into its
   recess.
6. **Switch and battery.** The switch goes into the back shell from inside,
   lever through the slot, with a dab of glue. The battery sits against the
   rail on the back wall; a little tape holds it.
7. **Close.** The back shell's key drops in above the top edge of the board,
   and two fingers plus a pad press the USB end of the board down. Three bumps
   click into the front shell; then the two M2 × 10 screws go in from the back.
   There is a fingernail slot on the left of the seam for opening it again.

## Known limits

- BOOT and RESET are not reachable with the case closed. Flashing over USB
  doesn't need them.
- The USB socket sits 2.75 mm inside the bottom face, so the hole is sized for
  a cable's plug body (13 × 7.5 mm); very chunky plugs may not reach.

## Designing your own case

Want a different shape? Go for it. Here is what we learned building this one,
so your first print has a better chance.

### Get the real board numbers

Don't measure with calipers if you can avoid it. Waveshare publishes a
dimension drawing on the board's wiki page, and the "3D diagram" download
(`ESP32-S3-Touch-LCD-1.28.zip`) has a STEP model, a DXF and a PDF. The
numbers we used:

| | mm |
|---|---|
| Cover glass | 38.51 across, 1.85 thick |
| Visible area | 33.40 across |
| PCB | 37.5 across, 39.49 from top to the flat USB end |
| USB end of the PCB | 25.28 wide, R2 corners |
| USB socket | 9.92 wide, 3.2 tall |
| Front of glass to back of PCB | 5.0 |
| Tallest part on the back, battery plugged in | about 4 (guess, allow more) |
| Top of the glass to the USB socket mouth | 41.0 |
| BOOT and RESET buttons | 21.9 apart, 32.35 above the USB mouth |
| Battery socket (MX1.25) | 21.4 above the USB mouth, on the right seen from behind |

### Things that caught us out

- **The glass is not a circle.** At the USB end it has a chin: 45° sides
  running down to a flat about 13.5 wide, plus a flex tail below it. Our first
  print used a round recess and the screen sat a few mm off-centre. Model the
  real outline (`glass2d` in the source).
- **Keep the glass recess tight.** About 0.25 mm clearance all round. We once
  stretched it 1.1 mm to let the board slide into place and the screen
  wandered around by about 1.5 mm.
- **Don't count on slide-under hooks.** We tried hooks that the PCB edge
  slides under at the USB end; in practice it would not go under them and
  that end of the screen sank when pressed. What works: the back shell clamps
  the board when it closes, with a key above the top edge and two small
  fingers plus a pad on the USB socket at the bottom, each about 0.1 mm clear.
- **The USB socket sits deep.** On this board it ends up a few mm inside the
  case wall, so make the hole big enough for the cable's plug body
  (we used 13 × 7.5), not just the metal tip.
- **Keep the front lip thin.** The whole glass is the touch surface and the
  on-screen buttons sit near the rim. A 1 mm lip, with the window about
  0.6 mm outside the visible area, works well.
- **BOOT and RESET get covered.** That's fine: flashing over USB doesn't need
  them. Add pinholes if you want them.

### Fitting it all in

- **Depth.** Glass to back of PCB is 5 mm, then about 4 mm of parts and
  plug, then the battery (a 602030 is 6 mm thick), then the back wall. Ours
  ends up 19.2 mm deep with chamfers; it is hard to go much thinner with this
  battery.
- **Battery.** 602030 (6 × 20 × 30 mm, 300 mAh) fits behind the board. Check
  the lead reaches the socket and that the plug has somewhere to go.
- **Battery polarity. Check it before anything else.** This one nearly
  cooked us. LiPo plugs come wired both ways round depending on the seller,
  and the plug fits the socket either way. Red goes to **+** (check the marks
  by the socket, or Waveshare's schematic). If yours is reversed, swap the two wires in the
  plug housing before it ever touches the board. And if your case design
  turns or flips the battery, make sure the leads still reach without
  twisting the plug the wrong way.
- **Switch.** A mini slide switch (SS12D00 type, body about 8.7 × 4 ×
  3.8 mm) spliced into the battery's red lead. A slot about 4.8 × 2.5 mm gave
  the lever room to travel. Glue it in; nothing else stops it backing out.
- **Screws.** M2 heat-set inserts (4 mm long, 3.5 mm OD) in 3.2 mm holes,
  4.5 mm deep. M3 doesn't fit at this size: the head recess breaks into the
  chamfer and the boss hits the PCB.
- **Seams.** 0.15 mm clearance where the shells meet, and small 0.3 mm snap
  bumps, gave a firm click that still opens with a fingernail slot.

### Printing without supports

- A raised bezel around a sunken screen panel needs supports if it's part of
  the front shell. We print it as a separate thin ring and glue it on, lined
  up with two short bits of 1.75 mm filament in matching holes.
- Print the front face down, so the face is flat and smooth.

### If you turn the board

The firmware assumes the USB socket points down. If your case holds the
board another way round, tilt-to-steer will go the wrong way: swap the axes
in `imuUpdate()` in `neon/hw.h` (look for `gravX` and `gravY`).

### Charging

Whatever case you make, leave the switch easy to reach: the board only
charges if USB is plugged in **before** the battery is switched on (see the
main README).
