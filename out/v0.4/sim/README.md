# Jellybee v0.4: bean simulation

A rigid-body simulation (Blender's Bullet engine) of the real STLs: deck, crown with guard, tube, chute, tray spout and
dish stand still; the disc and cone turn clockwise. Beans are ellipsoids sized from his measurements (14.6-16.0 long,
8.5-9.4 across, 1.1 g, friction 0.35). Script: Loose/scripts/jellybee-cad/beansim.py. Video of one run: beansim.mp4.

**What it can and can't tell us.** The disc turns at a fixed speed with unlimited force, so the simulation cannot
stall. Where a real motor would jam, the sim pushes the bean through. "Forced" below counts beans whose top was inside
the guard as they passed under it: those are the places a real machine would jam or squash a bean. Only 150 beans
(about 4 cm deep), not a full tube. Friction and bounce are guesses. It is a way to compare designs, not a test.

## What it found
1. **The v0.3 guard was too narrow** (24° each side of the exit). In sim, about 4 pockets in 10 dropped two beans.
   narrow-guard/.
2. **The 45° chamfer under the guard's leading edge made doubles worse**: it wedges a second bean down into the pocket
   instead of wiping it off. Removed; the edge is square now.
3. **The pocket was too long** (17.5 mm). Two small beans could stand in it side by side. Now 16.6 mm (longest
   measured bean + 0.6).
4. The lead-in ramp on the pocket (his call) made little difference once the other two were fixed. Kept.
5. **The chute, spout and dish work**: 411 of the 412 beans that left the disc, across all 19 runs, landed in the
   dish (one bounced out, in a variant run). None stuck in the chute and none got under the disc.

## Variants compared (wide guard; 30 pocket passes each after start-up, 2 seeds, 90°/s)
| Variant | Singles | Doubles | Empty | Forced under the guard |
|---|---|---|---|---|
| A: ramp, chamfered guard, 17.5 pocket (as first drawn) | 18 | 12 | 0 | 4 |
| B: ramp, square guard, 17.5 pocket | 23 | 7 | 0 | 4 |
| **C: ramp, square guard, 16.6 pocket (chosen)** | 27 | 3 | 0 | 1 |
| D: ramp, chamfered guard, 16.6 pocket | 22 | 7 | 1 | 4 |
| E: no ramp, square guard, 16.6 pocket | 27 | 2 | 1 | 0 |

## The design as it now stands (3 more runs: 2 at 90°/s, 1 at 45°/s)
37 pocket passes after start-up: 31 gave one bean, 4 gave two, 2 gave none. 4 beans were forced under the guard.
All 39 beans landed in the dish.

So in simulation about 1 pocket in 9 still gives two beans. The break-beam counts every bean, so the total is right
unless the double lands on the last pocket of a request (one bean over). Real beans will decide; the sim is soft
where real candy is not.

Files: final*.json (the design as it stands), variants/ (the table), wide-guard-first/ and narrow-guard/ (earlier runs).
Each JSON has the drop times, beans per pocket pass and where every bean ended up.

## Cutaway videos (one more run: 150 beans, 60°/s, 9 s)
The same run from four cameras: beansim-section.mp4 (cut through the axis and the exit, square-on; -slow is quarter
speed), beansim-cut34.mp4 (the same cut from above and in front), beansim-top.mp4 (straight down, crown, cone and pile
hidden: only the beans in pockets), beansim-whole.mp4, and beansim-section+top.mp4 (two side by side). This run gave
one bean from each of the 11 pockets that passed after start-up, all in the dish (cut.json).
