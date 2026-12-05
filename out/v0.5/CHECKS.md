# Jellybee v0.5: pre-print checks (re-run 2026-12-05 after the cone and guard changes)

Run from the model by `Loose/scripts/jellybee-cad/checks.py` (results in checks.json), plus `motion_check.py` and the
clash check in `jellybee.py`. All are checks of the CAD, not of a printed part.

## What the checks found and what changed
| Found | Fix |
|---|---|
| The disc floated only 0.5 mm above the deck. The 5.1 bore lets the disc rock about 0.2 mm at its rim, and print error comes off the rest. | Gap under the disc and under the guard are both 1.0 mm now. The disc is 9.5 thick, so the pocket is still 10.5 deep. |
| One chute insert sat 0.7 mm from an LED pocket in the deck (an insert needs about 1.6 mm of plastic round it). | Both chute screws moved inward; every insert now has a full 1.6 mm sleeve. |
| One chute screw's driver path grazed a hanger arm. | Fixed by the same move. |
| The set-screw insert in the hub had 1.5 mm of plastic above it. | Hub is 14 mm tall (was 12): 3.5 mm above the insert. |
| The cone's bore ended in a flat 14 mm ceiling (a bridge inside the part). | Pointed roof at 46°, prints without bridging. |

## Results (after the fixes)
1. **Clash:** none across all bodies.
2. **Motion:** disc, cone, coupler, wire and bee through a full turn in 5° steps: no contact. Smallest gaps 0.8 (disc to
   crown, radial), 1.0 (disc to deck and to guard), 2.2 (cone ribs to guard).
3. **Insert walls:** all 16 inserts have a solid 1.6 mm sleeve.
4. **Screw lengths** (inserts measured 2026-12-03: M3 x 4, holes 4.0): every screw engages 4.0-5.0 mm of thread and
   none bottoms out; an M3 x 12 also fits wherever an M3 x 10 is called for. The tightest is the motor:
   M3 x 8 through the 4 mm plate leaves 4.0 mm in a 4.5 mm deep thread. Do not use anything longer than 8 there.
5. **Tool access:** a straight 5 mm driver reaches every screw: posts and crown from the top with the crown on, hanger
   from the top with the crown off, chute from below with the motor hung, the motor screws between the gussets, and
   the hub's set screw over the crown's rim.
6. **Assembly order,** each step moved along a straight vertical path in 5 mm steps: deck module onto the posts, shell
   (with speaker and figure eight in it) over the posts, deck module down into the shell, crown over the disc, cone
   over the hub, disc onto the rod. Nothing touches.
7. **Bean gaps:** no gap a bean can enter (largest 1.0 mm; smallest bean 8.46). At rest each neighbouring pocket
   overlaps the exit slot by 4.3 mm, about half a bean's width.

8. **Simulation re-run with the 1.0 mm gaps** (150 beans, 15 pockets after start-up): 14 gave one bean, 1 gave two,
   none empty, none forced under the guard, all 16 beans in the dish (sim/recheck-gap1.0.json). Same as before the change.

## Overhangs in the stated print orientation
Faces pointing down more steeply than 45°, above the first layer.
| Part | What it is | Needs |
|---|---|---|
| motor_mount, trim_dish | none | nothing |
| trim_plinth | ceilings of the 3 screw counterbores underneath (63 mm2) | nothing (6 mm bridges) |
| deck | ceilings of the 18 LED pockets (6 x 10 mm each) | nothing (6 mm bridges) |
| disc | the 0.4 mm relief ring underneath | nothing |
| shell | top of the bean window (23 mm bridge), USB opening, the eight's curves, grille points | nothing; small features |
| chute | the upper side wall, a 22 mm bridge along the duct (894 mm2) | prints as a bridge; add supports if it sags |
| trim_crown | underside of the guard (1,189 mm2, 9.8 mm above the bed) | **supports** |
| cone | none now (the arms are gone) | nothing |

Largest footprint: the tray, 225 x 196 mm, 86 tall.

## Will the motor turn a full tube? (estimate, the weakest point)
- A full tube is about 0.9 kg of beans, so about 9 N pressing on the disc and cone.
- Friction torque with a coefficient of 0.4 at a mean radius of 30 mm: about 0.11 N·m. Wiping beans off at the guard
  adds to that; allow double: **about 0.2 N·m.**
- The motor holds 0.45 N·m at 2 A. Run at a sensible 1.2-1.4 A it gives about **0.27-0.32 N·m.**
- So the margin is about 1.3 to 1.6 times. That is thin. Test with a full tube early. If it stalls: raise the run
  current, lower the fill line, or change to a geared motor.

## Suggested first prints (any filament; these beans get thrown away)
1. `test_coupon.stl`, about 20 minutes. Try the bearing, rod, an insert, an M3 screw, a bean and an LED bead in it.
2. The mechanism: deck, disc, trim_crown, cone, chute, motor_mount (about 450 cm3 solid; very roughly 200 g at 15% infill).
3. The tray with its posts is the longest print (251 cm3 solid, roughly 110 g). The mechanism can be tested without it,
   with the deck propped on two stacks of books and a bowl under the chute.

## Still not checked
Real print tolerances (the coupon answers these), the bearing press fit, light through the
crown, wiring, motor heat, and real beans.
