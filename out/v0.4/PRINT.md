# Jellybee v0.4: printable parts, hardware, fits

STEP: jellybee_v0_4.step (named bodies). STLs: one per part. Sizes in mm. Nothing here has been printed yet.

## How it goes together (changed from v0.3)
- **Frame:** the gold tray has 3 tall posts. The deck screws onto the post tops. The motor hangs under the deck on its
  own hanger. So tray + deck + mechanism stand and run with **no shell** (for testing).
- **Shell:** a skin with no structure. It drops over the posts onto the tray (3 screws from below). The deck module
  then goes in from the top.
- **Crown:** the gold jar collar, the seat for the acrylic tube, and the guard over the exit are one part, screwed to
  the deck from the top with 3 screws.
- **Chute:** a closed duct under a slot-shaped exit. It ends inside the shell; a gold spout on the tray carries the
  bean out to the dish.

## Print first: the fit coupon
Ready-made plate: `print-1-fit-test.3mf` (the coupon and two sensor spacers, laid flat). Geometry only: choose the
printer, filament and settings in the slicer.

`test_coupon.stl` (74 x 30 x 9.5, about 20 minutes): the bearing seat, the 5.1 rod bore, an insert hole, an M3 hole with
counterbore, the break-beam dome hole, one bean pocket and one LED pocket. Try the real parts in it before any long print
and tell Jaws what was tight or loose.

## Parts
| Part | Filament | Size | Print orientation | Supports | Hardware / notes |
|---|---|---|---|---|---|
| trim_plinth (tray + 3 posts + spout) | Silk+ Gold | 225 x 196 x 86, about 251 cm3 solid | as it stands, flat bottom on the bed | none | 3 inserts in the post tops. 3 counterbored holes underneath for the shell screws. Pinned board standoffs (no screws) and the USB-C cradle are part of it. |
| shell + diffuser_lemniscate | Matte Charcoal + White, one multi-material print | 208 x 180 x 85 | upright | none | The white figure eight holds the two charcoal islands, so they print together. 3 inserts from below in the corner bosses. 20 LED pockets behind the eight. The speaker grille is a hexagon of 37 small hexagons (4.4 across flats, 5.6 pitch, points up). A 4 mm rim inside (40.3 bore, open at the top) locates the speaker for gluing; no separate ring. |
| deck | PLA Pure Absolute Black | 200 x 173 x 9 | bean side up; the underside is flat | none | From the top: 3 inserts (crown), 7 counterbored holes (3 posts, 4 hanger), the 625 seat. From below: 2 inserts (chute), 18 LED pockets. |
| trim_crown | Silk+ Gold | 150 dia x 15.8 | flat side down | **yes: under the guard only** (a 100° shelf, 9.8 mm above the bed) | 3 deep counterbores. 18 light holes line up with the deck's LEDs. |
| disc | PLA Pure Apricot | 88 dia x 23.5 | hub up | none (flat underside; a 0.4 mm relief ring keeps it off the bearing's outer race) | 1 insert, radial, in the hub. M3 x 6 set screw onto the rod. |
| cone | PLA Pure Apricot | 74 x 66 x 34 | base on the bed | **yes: under the 3 arms** (8 mm) | Slides over the hub; the hub's flat keys it. |
| chute | PLA Pure Absolute Black | 66 x 61 x 50 | on its side, flange side up | none; one 22 mm bridge | 2 x M3 x 8 up into the deck. Two 5.6 mm holes for the break-beam domes. |
| sensor_spacer (print 2) | PLA, any | 12 dia x 2.95 | flat | none | A ring on each break-beam LED, between its 8 mm collar and the chute wall, so the LED's tip ends flush inside the duct. |
| motor_mount (hanger) | PLA, any | 126 x 126 x 38 | plate on the bed, pillars up | none | 4 inserts in the pillar tops. 4 x M3 x 8 into the motor's face. A gusset on each arm; strength numbers in STRENGTH.md. Use PETG or PLA Tough+ if the motor runs warm. |
| trim_dish | Silk+ Gold, or the brass bowl | 68 dia x 16 | | none | Lowered to 16 mm so it sits under the spout. |
| bee_body / bee_stripes / bee_wings | Yellow / Black / White | | belly down | | Glued onto the brass wire. |

## Hardware: please confirm before printing
All screws are M3 socket-head. Counts are exact for this model.

| Where | Screw | Qty | Insert |
|---|---|---|---|
| Deck to the 3 posts (from the top) | M3 x 10 | 3 | 3, in the post tops |
| Deck to the motor hanger (from the top, under the crown) | M3 x 10 | 4 | 4, in the pillar tops |
| Crown to the deck (from the top) | M3 x 10 | 3 | 3, in the deck's top face |
| Tray to the shell (from below) | M3 x 10 | 3 | 3, in the shell's corner bosses |
| Chute to the deck (from below) | M3 x 8 | 2 | 2, in the deck's underside |
| Motor to the hanger | M3 x 8 | 4 | none (threads in the motor, 4.5 deep) |
| Disc hub set screw | M3 x 6 (a grub screw or a normal screw) | 1 | 1, radial in the hub |
| **Total** | **M3 x 10 (or 12): 13, M3 x 8: 6, M3 x 6: 1** | 20 | **16 inserts, M3 x 4** |

Any of the 13 M3 x 10 can be an M3 x 12 instead: those holes are deep enough for either. The chute and motor screws
must be 8 mm (a longer screw bottoms out in the motor).

The main board needs no screws: each standoff has a 1.8 mm pin for the board's corner hole, and a dab of hot glue
holds it. Also needed: one 5 mm rod cut to 44 mm.

**Inserts, measured 2026-12-03:** M3 x 4 (4 mm long, 3.81 mm pilot end). The holes are 4.0 mm, so the pilot end drops
in and the knurls bite. Holes are 5.5 to 8.5 mm deep, always deeper than the screw reaches.

## Fits (clearances in the model)
His rule: +0.1 mm on a hole when something must fit in it.

| Pair | Fit |
|---|---|
| 625 bearing in the deck | 16.1 bore (his rule), on a 3 mm shoulder under the outer race; it stands 1.0 proud and the disc sits on its inner race |
| Disc bore on the 5 mm rod | 5.1 (his rule); the set screw takes up the play |
| Rod through the deck under the bearing | 11 mm hole, no contact |
| Disc in the deck recess / crown | 0.8 radial; the disc floats 1.0 above the recess floor, carried by the bearing's inner race |
| Guard above the disc | 1.0; square leading edge (no chamfer), 50° each side of the exit |
| Pocket for the bean | 16.6 x 10.9 slot, 10.5 deep = 9.5 disc + 1.0 gap (longest bean + 0.6, widest + 1.5); 3 mm ramp on the leading end |
| Acrylic tube in the crown groove | 0.6 each side, 3 deep (the tube flexes oval) |
| Jar in the crown slot | 7 mm slot for 3 mm glass, 10 deep (copied from the wooden base) |
| Cone over the hub | 0.2 all round |
| Heat-set inserts (M3 x 4, measured) | 4.0 hole, 5.5-8.5 deep |
| M3 clearance / counterbore | 3.4 / 6.2 |
| Shell over the deck | 0.3 all round |
| PD board in its cradle | 11.9 slot for the 11.5 board |
| Break-beam LEDs in the chute | 5.6 hole for the 5.0 LED (measured); 8 x 0.75 collar sits on a 2.95 spacer ring |

## Checked vs not checked
- **Checked in CAD:** the clash check is clean across all 25 bodies. Every printed part is one solid (the shell's two
  islands are held by the white eight). The motion check turns the disc, cone, coupler, wire and bee a full turn in
  5° steps against every fixed part: no contact; the smallest gaps are 0.5 (disc to deck), 0.8 (disc to crown and
  guard) and 1.0 (cone ridges to guard). I rendered each printed part alone and looked at it (review/).
- **Simulated:** beans through the mechanism, see sim/README.md. A simulation, not a test.
- **Not checked:** real print tolerances, the bearing press fit in PLA, wire lengths and connectors,
  motor torque with a full tube, light through the crown's holes, and real beans.
