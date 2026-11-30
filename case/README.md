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
3. **Switch.** Cut the battery's **red** lead only (never both at once: the
   cutters would short the cell). Battery side to the switch's **middle** pin,
   board side to one **outer** pin; trim the unused pin. Heat-shrink both joints.
4. **Board.** Front shell face down, drop the board straight in, glass into its
   recess.
5. **Switch and battery.** The switch goes into the back shell from inside,
   lever through the slot, with a dab of glue. The battery sits against the
   rail on the back wall; a little tape holds it.
6. **Close.** The back shell's key drops in above the top edge of the board,
   and two fingers plus a pad press the USB end of the board down. Three bumps
   click into the front shell; then the two M2 × 10 screws go in from the back.
   There is a fingernail slot on the left of the seam for opening it again.

## Known limits

- BOOT and RESET are not reachable with the case closed. Flashing over USB
  doesn't need them.
- The USB socket sits 2.75 mm inside the bottom face, so the hole is sized for
  a cable's plug body (13 × 7.5 mm); very chunky plugs may not reach.
