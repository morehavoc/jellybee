# Jelly bean dispenser (Christmas gift for Danny and Bethany)

Thread t-770afzny. Started 2026-11-28. Due before Christmas (about 4 weeks).

## Goal
WiFi device that dispenses an exact number of jelly beans on command. Local web page, REST API, and an MCP
endpoint so any app or AI can hand out rewards.

## Accuracy plan
1. Pick one bean: Jelly Belly (the most uniform common bean, about 10 mm wide and 15–18 mm long; measure a bag before
   locking the CAD).
2. Meter it: a 3D-printed rotating disc with bean-sized pockets under the hopper, plus a stirring finger so beans don't
   bridge. One pocket holds exactly one bean (the same idea as a planter's seed meter).
3. Count what actually falls: an IR break-beam across the exit chute. Firmware turns the disc until the beam has
   counted N beans, so a missed or double pocket doesn't matter. This closed loop is what makes it accurate.
4. Jam handling: if no bean for X seconds, reverse briefly and retry; after a few tries report "empty or jammed".

## Hardware (draft)
- ESP32-S3 board (he has used the Metro ESP32-S3)
- Small stepper (28BYJ-48 + ULN2003) or an N20 gear motor
- IR break-beam pair (Adafruit 3mm or 5mm)
- Optional: a button for manual dispensing, an LED ring, a low-level sensor in the hopper
- 3D-printed hopper (about 1 lb of beans), disc, chute, and cup

## Firmware / API (draft)
- WiFi setup with a captive portal (WiFiManager), then mDNS at jellybeans.local
- Web page: Dispense 1/3/5, count today, hopper status, settings (daily cap, token)
- REST: `POST /api/dispense {"count": n, "reason": "..."}`, `GET /api/status`, `GET /api/history`
- MCP (Streamable HTTP at `/mcp`): tools `dispense(count, reason)`, `status()`, `history()`
- Bearer token on API and MCP; a daily cap and a per-call max so an AI can't empty it

## Decisions (2026-11-29)
- Jelly Belly only. One machine. Brain: his last spare XIAO ESP32-C6. Torque matters. Buy from Amazon where possible.
- Hopper: his glass bell jar, sitting on the base; beans rest on a funnel floor inside it, and you lift the jar to refill.
- Look: as extravagant as possible, with hidden LEDs. Concepts A Apothecary / B Clockwork / C Specimen in
  Loose/files/jelly-bean-dispenser/concepts.html (+ .png).

## Draft parts list (not priced yet)
- XIAO ESP32-C6 (have)
- NEMA 17 stepper, pancake or 40 mm (high torque, and its torque holds at low speed) + TMC2209 driver (silent;
  StallGuard can sense a jam)
- 12 V 2 A supply + a 12→5 V buck for the XIAO and the LEDs (or his UBEC)
- IR break-beam pair, 3 or 5 mm
- WS2812B / SK6812 ring or strip for the collar, plus a short strip under the dish
- Optional: GC9A01 1.28" round display (concept C), an arcade or brass push button, a small I2S speaker for a chime
- Printed parts, M3 heat-set inserts and screws, felt pads

## Open questions
- Bell jar size: inside diameter of the rim, height, and whether the rim is flat ground glass

## Aimed at Danny (2026-11-29)
He wants it in Danny's taste, not his own. Danny (Daniel Reeves) co-founded Beeminder with Bethany Soule and writes
AGI Friday. In Oct 2013 on the Beeminder forum ("Automated positive reinforcement",
https://forum.beeminder.com/t/automated-positive-reinforcement/1460) Danny asked for a randomized reward schedule,
"dispense a jellybean with probability 1/3", and an honor-system version where a "pleasant pavlovian bell chimes".
Concept "Jellybee" (Loose/files/jelly-bean-dispenser/concept-danny.html): honeycomb base, an LED infinibee flying a
figure-eight track, a real brass bell struck by a solenoid, built-in reward schedules (fixed, probability, Poisson,
maximum dry spell), a Beeminder webhook trigger, and MCP tools roll/dispense/status/history.

## His calls (2026-11-29, later)
- Bee themed. No physical solenoid bell: they tried one before and couldn't make it quiet. Plan instead: a sampled chime
  through a MAX98357A I2S amp and a small speaker, with adjustable volume.
- Bethany asked him to build this long ago; she may do the integration coding (Beeminder etc.). So: firmware exposes a
  clean REST/MCP API and webhook hooks, and is open for her to change (OTA updates from the web page).
- USB-C power wanted. Plan: USB-C PD trigger board (15 V) from a 30 W+ PD charger shipped with the gift; TMC2209 runs
  the NEMA 17 at 15 V; a buck converter makes 5 V for the XIAO, the LEDs and the amp.
- Figure-eight LED track options: a small custom PCB with ~40 WS2812-type LEDs on an exact lemniscate (ordered from
  JLCPCB, about 1–2 weeks) under a printed diffuser (recommended), or side-bend "S-type" addressable strip in a printed
  channel (fallback).
- Refill: lift the bell jar off by its knob, pour beans onto the funnel floor, set the jar back (assuming it's an
  open-bottom cloche).

## Filled to the top (2026-11-29)
Danny will fill it as full as possible. Consequences:
- Weight: Jelly Belly is roughly 400 beans per lb, about 2.5 cups. A 4 L jar holds about 6–7 lb, and all of that
  presses on the disc. Fix: a printed baffle cone over the disc so it only feels a small column of beans (the way grain
  hoppers and gumball machines do it), plus a soft flap at the pocket edge so the motor never shears a bean. The TMC2209
  senses stalls and backs off.
- Refill: lifting an open-bottom jar off a full pile spills it. Options: (1) fill through the top if the jar has a
  removable knob or stopper; (2) jar locks into a collar with a rotating shutter: twist off, flip, fill rim-up, lock,
  flip back, twist on (the shutter opens). Waiting on his jar details.

## Jar and fill limit (2026-11-29)
- Jar: Farmlyn Creek glass dome cloche with wood base, listed at 5.1 x 5.1 x 10 in (https://www.amazon.com/dp/B08C4HRNYV),
  open bottom. He'll measure the real inside diameter and height.
- Keep the lift-off jar refill. To stop overfilling and spills: a clear acrylic tube (about 4 in OD, about 6 in tall)
  stands on the base inside the jar and holds the beans. Lifting the jar never spills, and the tube's rim is the
  maximum fill. The LED ring underneath edge-lights the tube so its rim glows. A small bee on a thin brass wire rises
  from the baffle cone's tip and hovers just above the rim: "fill to the bee". A 4 in tube 6 in tall holds about
  1 L, roughly 1.8 lb or about 700 beans.

## CAD v0.1 (2026-11-29)
Source: Loose/scripts/jellybee-cad (build123d model jellybee.py, Blender render.py, README). Output:
Loose/files/jelly-bean-dispenser/cad/v0.1 (jellybee_v0_1.step for Fusion, STL per part, render-hero/front/inside.png).
- Hex base, 180 mm across the flats and 95 mm tall, on a brass-look plinth 196 mm across. The figure-eight window is
  on the front face, the chute and dish on the front-right, a honeycomb speaker grille on the back-left, USB-C at the
  back.
- Deck with grooves for the jar and the acrylic tube (4 in tube, 150 mm tall, about 0.97 L, LED ring under its rim).
- 92 mm metering disc with 8 bean pockets at a 34 mm radius, agitator ribs, a baffle cone riding on the disc, and a
  guard over the exit sector.
- Exit hole, then a 35° chute, the break-beam, and a 68 mm dish. NEMA 17 pancake on posts below the funnel, a coupler,
  and a 5 mm shaft through a 625-2RS bearing in the deck, so the weight of the beans rests on the deck.
- The clash check (every pair of parts) is clean. Still to do: the real jar and bean measurements, honeycomb surface
  on the shell, a nicer spout and dish, the bee's wings (they render blocky), and the shell split for printing.
- 3D viewer: Loose/files/jelly-bean-dispenser/cad/v0.1/viewer.html (whole thing or mechanism only) and jellybee.usdz
  (iPhone AR). Diagrams: section-AA.svg/.png (the bean path) and plan-disc.svg/.png (how the metering works).

## Brass and agitator (2026-11-29)
- He likes the concept but isn't sure how we'd get brass. Plan: print the trim (plinth band, chute, collar) in silk
  gold or brass-filled PLA, finished with Rub 'n Buff if needed. Buy the dish (a small brass trinket dish or bowl) and
  use K&S brass rod for the bee's wire. Fallback: drop brass for honey-gold.
- Agitator for v0.2: the cone already turns with the disc. Add (a) 2–3 curved sweep arms on the cone skirt, about
  3 mm above the pockets, that push beans into them, and (b) a "honey dipper" spindle with ridges up the centre that
  breaks arches in the column (it turns, so the bee turns slowly as it dispenses). Firmware: a small back-and-forth
  jiggle before each dispense, and a reverse on a jam.

## Power decision (2026-11-29)
USB-C PD, with the trigger set to **9 V** instead of 15 V. The disc turns slowly, so the stepper's torque comes from
the current the TMC2209 sets; more voltage only helps at higher speed. Nearly every USB-C charger of 18 W or more
supplies 9 V, while many phone chargers don't do 15 V. Budget: about 1 A for the motor plus the LEDs and amp, within
2 A at 9 V. Ship it with a 20–30 W charger anyway. Firmware reads the input voltage (a divider to a XIAO ADC pin);
under about 8.5 V it doesn't move the motor and shows a "needs a USB-C charger" light pattern.

## Beeminder webhook (his idea, 2026-11-29)
Every time the machine is triggered, it adds a datapoint to a Beeminder goal, which makes a counting-up goal of rewards.
- Firmware sends `POST https://www.beeminder.com/api/v1/users/{user}/goals/{goal}/datapoints.json` with `auth_token`,
  `value`, `comment` and `requestid` = the dispense id, so a retry never double-counts.
- value = 1 per trigger (his description; "value = beans dispensed" is a setting). The comment holds how many it
  dispensed, plus who triggered it and why, e.g. "🐝 3 beans · Claude via MCP · finished the run"; "0 beans" when the
  random roll misses.
- Setup page: Beeminder username, goal slug, auth token (stored on the device, never shown again), on/off, value mode.
- If it's offline, datapoints wait in a small flash queue and send when it reconnects.
- A generic outbound webhook alongside it: JSON POST to any URL on each dispense (id, count, source, reason, time),
  for Bethany to wire up whatever she likes.

## Webhook, simplified (his call, 2026-11-29): keep it maintainable
One "Webhook" section on the settings page. That replaces the separate Beeminder + generic webhook design above.
- Fields: **URL**, **API token** (optional), **Value: 1 per trigger / bean count**.
- If the URL is a Beeminder goal URL (`https://www.beeminder.com/<user>/<goal>`), the firmware sends a Beeminder
  datapoint: `POST /api/v1/users/<user>/goals/<goal>/datapoints.json` with auth_token, value, the comment
  ("🐝 3 beans · <source> · <reason>"), and requestid = dispense id.
- Any other URL gets a plain JSON POST: `{"id","beans","value","source","reason","time"}`, with
  `Authorization: Bearer <token>` if a token is set.
- Delivery: try 3 times with backoff, held in RAM only (no flash queue). The requestid keeps Beeminder from counting
  a retry twice.
- About 100 lines in a single `webhook.cpp`, so it's easy for Bethany to read and change.

## Jar measured (2026-11-29)
- Glass: OD about 130, wall about 3, ID about 123.5–124 mm; straight inside height 190 mm to where the dome starts.
- Wooden base slot: ID 117.3–117.8, OD 131.5–132.3 mm. Our printed slot copies it at 117.5 / 132.0 (about 7 mm wide,
  so the 3 mm glass has room). Slot depth still to measure (4 mm assumed).
- CAD (v0.2-wip, Loose/files/jelly-bean-dispenser/cad/v0.2-wip): jar and slot at the measured sizes, tube now
  100 x 2 mm and 165 mm tall (it ends below where the dome starts, and the bee hovers just above it). About 1.1 L,
  roughly 1.8 lb of beans. Clash check clean.

## LEDs and jar seat (his calls, 2026-11-29)
- No custom figure-eight PCB and no side-emitting tape. Use one **WS2812B addressable fairy string** (BTF-LIGHTING,
  50 LEDs on copper wire, 10 cm apart, 5 V, GRB; https://www.amazon.com/dp/B0BVZLSDH6, $8.49): about 20 LEDs glued
  into divots behind a printed white figure eight (the extra wire between LEDs loops behind it), about 18 in divots
  under the tube rim, about 6 around the bee. Feed 5 V at the start of the string; we only use about 4.5 m.
- The bee doesn't spin. Its wires can't go up a turning spindle, so a stationary printed halo ring sits on the tube rim,
  holding about 6 LEDs, with the bee hanging inside it on brass wire. The halo's wire runs down between the tube and the
  glass. The agitator spindle turns on its own below it.
- The jar slot goes deeper than the wood's 4 mm: about 10 mm, using a raised silk-gold collar on the deck, so the jar
  sits firmly.
- The tube doesn't need to reach the top: 150–165 mm, which leaves the bee room and lowers the weight on the disc.

## Lights ordered; the bee's wires go up a fixed brass post (2026-11-29)
- The fairy string is ordered. Power: one WS2812B is about 60 mA at full white, so 45 of them is up to 2.7 A at 5 V.
  The firmware caps the LEDs at about 1.5 A (FastLED power limit), which suits the MP1584 buck and the 9 V budget.
  The normal glow uses a fraction of that.
- His idea: run the bee's LED wires up a brass tube in the middle. That needs the centre post to stay still, so v0.2
  changes the drive: a **stationary 5/16 in brass tube** (K&S 8211, 0.029 in wall, ID about 6.5 mm) is fixed in the
  deck. The disc and agitator turn around it on a printed bushing. The motor moves off-centre and drives the disc
  through a printed ring gear on the disc's underside, which also adds reduction (more torque). The fairy string runs
  base → figure eight → tube rim → up the post → bee halo (the end of the chain). The 5 mm shaft, coupler and 625
  bearings become spares.

## Keep it simple (his call, 2026-11-29)
No lights at the bee for now, no brass tube and no off-centre drive. The design goes back to: motor under the centre,
shaft through the deck bearing, and the bee on the 1/16 in brass rod riding on the cone (it turns slowly while
dispensing). The fairy string lights only the figure eight (~20) and the tube rim (~18), leaving about 12 spare.
This replaces the "brass post" plan above.

## Bean weights (measured 2026-12-02)
- 10 beans = 10 g, 20 = 21 g, 30 = 32 g, 40 = 42 g, so about 1.05 g per bean.
- 1 level cup = 227 g (about one standard 8 oz bag), so the bulk density is about 0.96 g/ml and a cup holds about 215
  beans.
- The tube (v0.2-wip, 96 mm ID, about 1.09 L usable) holds about 1.05 kg: **about 1,000 beans, 2.3 lb, 4–5 cups/bags**.
  That's more than the earlier 1.8 lb estimate, so the disc takes about 1 kg at full fill and the baffle cone matters.

## Bean calipers (2026-12-02)
| # | length | diameter (widest) | thinnest |
|---|---|---|---|
| 1 (black / licorice) | 15.25 | 9.15 | 8.8 |
| 2 | 15.47 | 9.2 | |
| 3 | 15.3 | 9.11 | |
| 4 | ~15.3 | 8.75 | |
| 5 | 14.6 | 8.46 | |
| 6 | 15.7 | 8.8 | |
| 7 | 16.0 | 9.4 | |
| 8 | 15.2 | 8.6 | |
| 9 | 14.8 (dictated "14.88.8") | 8.8 | |
Range: length 14.6–16.0 (mean 15.3), diameter 8.46–9.4 (mean 8.9).
Pocket: 17.5 x 10.9 mm rounded slot (largest bean + 1.5 mm) in a 10 mm disc. Two of the smallest beans need 16.9 mm
side by side or 29 mm end to end, so a pocket can't hold two. A bean can stand on end in the slot (6 mm proud):
the guard's leading edge is chamfered and flexible to tip it over. Applied in cad/v0.2-wip; clash check clean.
Nearly cylindrical, so two numbers (length + diameter) are enough from here on.
- Pocket lead-in (his call, 2026-12-02): a one-sided chamfer on each pocket's leading/approach edge so beans settle in
  instead of rattling across the opening (as in Engineezy's ball-sorting machine). Jelly beans are heavy for their
  size, so it should matter less than with ping-pong balls, but it's cheap to add.

## Parts measured (2026-12-02)
- Acrylic tube: OD 99.9 mm unsqueezed (it flexes oval to about 98.6), wall 2.0, so ID about 95.9. The groove in the
  deck is OD + 1.2 / ID − 1.2 so it can take the oval.
- Motor: STEPPERONLINE **17HS16-2004S1** (2 A). Its drawing (photo media/2026-12-02-motor-drawing.jpg): 42 max square
  (42.2 measured), body 40 max (39.5 measured), boss Ø22 x 2, shaft Ø5 x 23 with a D-flat (4.5 across), M3 holes
  31 x 31 at 4.5 mm depth, 4-pin 2.54 Harwin connector.
- Both applied in cad/v0.2-wip; clash check clean (the 40 mm body still clears with the motor top at z 64).
- Coupler: 14 OD x 25 mm. The motor drops 4 mm (top at z 60) so the coupler clears the deck bearing.
- USB-C PD trigger board: 23.0 x 11.5 mm, 4.25 mm tall with the socket. The socket sits 0.5 mm in from the board
  edge, so the back wall is thin at the port (or the board slides in from inside).
- Treedix break-beam modules (both the same): housing 10.1 W x 20 H x 8.05 D, 13.77 deep including the 5 mm LED
  dome, with one mounting hole under the LED and a 3-pin JST lead. The domes poke through holes in the chute walls.
  The beam moved 34 mm down the chute because at 22 mm the modules hit the 40 mm motor. Clash check clean.
- Speaker (Gikfun 40 mm): OD 39.9, 21 mm deep, no tabs; the front rim's inside is 36. Mount: face-down in a printed
  40.4 mm pocket behind the honeycomb grille on the back-left face, held by a printed clamp ring with 2 M3 screws.
- Fairy-string LED bead: a resin blob 9.3 long (along the wire) x 5.5 wide x 4.5 deep, the LED in the middle
  facing up. Divots: 10.0 x 6.0 x 3.2 deep pockets with 1.8 mm wire channels at each end, the LED facing the
  diffuser, with about 1.5 mm of white PLA in front. (Wire thickness assumed about 1.5 mm; check.)
All measurements are in; next is CAD v0.2.
- His call (2026-12-02): LED pockets are plain 10 x 6 x 3 mm holes, no wire notches (the wires leave from the bead's
  sides; the bead is hot-glued in from the back). The speaker sits straight on the inside of the honeycomb grille,
  held by a simple printed ring and/or hot glue, no screws.

## CAD v0.2 (2026-12-02)
Output: Loose/files/jelly-bean-dispenser/cad/v0.2 (jellybee_v0_2.step, one STL per part, PRINT.md with the parts and
filament per part, render-hero/inside.png, section-AA/plan-disc diagrams, viewer.html, jellybee.usdz).
Clash check clean. Changes from v0.1:
- All measured parts in: jar, slot, tube, beans, motor (40 mm), coupler, PD board, break-beam modules, speaker, LED beads.
- Jar collar: a separate Silk Gold ring, 1 mm floor + 10 mm deep slot (was 4 mm in wood).
- Pockets 17.5 x 10.9 with a one-sided 3 mm lead-in chamfer; disc now 88 mm.
- Guard: 6 mm tall, chamfered leading edge, two legs to the deck (it must not turn).
- Agitator: the cone is solid now, with 4 ridges and 3 arms just above the guard.
- Light: a white ring under the tube with 18 plain LED pockets; the figure eight is a white plug plus backing with 20
  pockets (hot glue).
- The speaker sits on the grille inside a printed ring; the break-beam domes go through holes in the chute; the
  USB-C opening is lined up with the PD board's socket; the chute is now black PLA Pure.
- Still open: test-print the disc, guard and deck with real beans; the dome's real height (the model's dome is a
  hemisphere, so the jar may be shorter than drawn); the bee wings render as a block (cosmetic).

## Honest status of v0.2 (2026-12-02, after he challenged it)
v0.2 is a layout and mechanism model: the right sizes in the right places, clash-free. It is **not** a buildable
design yet. Missing for v0.3:
1. **How the parts join.** The deck floats inside the shell (no ledge or screws). Nothing ties the plinth, shell and
   bottom plate together. The chute, guard and collar have no fasteners (only "glue").
2. **Drive.** The disc bore is round (needs a D-bore or a set-screw hub on the D-shaft). The cone isn't keyed to the
   disc. There's no thrust face or clearance stack checked (disc on deck, bearing, coupler gap). The shaft length isn't
   checked against the parts.
3. **Electronics.** The boards are floating placeholders: no standoffs or clips, no wiring routes or strain relief, no
   way to open it for service.
4. **Printability.** Print orientation, overhangs and supports aren't checked. The shell with its window plug, the
   grille, and the chute's slope need thought. No tolerances or fit clearances per mating pair.
5. **The real dome height** of the jar, and an assembly order.
- His call (2026-12-02): go ahead with v0.3 covering all five gaps. The disc grips the round 5 mm rod with an **M3 set
  screw** in a hub on the disc's underside (an M3 heat-set insert in the hub, radial), not a D-bore. A small flat
  filed on the rod where the screw lands is optional. The coupler's own set screws grip the rod and the motor's D-flat.

## CAD v0.3 (2026-12-02): the buildable pass
Output: Loose/files/jelly-bean-dispenser/cad/v0.3 (jellybee_v0_3.step, STLs, PRINT.md with orientation and fits,
ASSEMBLY.md with the order and service steps, renders, section/plan, viewer.html, usdz). Clash check clean; every part
is one solid except the shell (its 2 figure-eight islands are held by the white eight printed in the same job).
- Joining: 6 corner columns in the shell with inserts top and bottom. The deck screws down into them. The gold plinth
  is now the removable service tray (6 screws up), carrying the motor bracket, main-board standoffs and the PD
  cradle. The chute has 2 ears screwed into the deck, the collar 3 screws up through the deck, and the guard 2 brass
  pins.
- Drive: the motor hangs from a bracket on its face (it was wrongly on posts under it before). Coupler 60.5–85.5.
  The 625 bearing sits in the deck with a shoulder under the outer race. The disc's thrust boss rides on the inner
  race, so the bean load goes to the deck. The set-screw hub is on top of the disc, and the cone is keyed over it.
  The rod is cut to 40 mm.
- Electronics: one 70 x 50 perfboard (XIAO, TMC2209, buck, amp) on 4 standoffs, and the PD board in a cradle lined up
  with the USB-C opening.
- The rim LEDs moved into 18 pockets in the deck under the tube (no separate white ring: the old ring channel cut
  the deck in two).
- Not verified: print tolerances, the PLA bearing press, cone-arm supports, wire lengths, torque with a full tube,
  and real metering. Test-print the deck, disc, cone and guard first.

## CAD v0.4 (2026-12-02): frame, crown, chute, and a bean simulation
After his review of v0.3 (he couldn't see how the guard was held, asked what the bearing does and what the notches on
the pockets were, wanted the deck to stand without the shell, and saw a ledge in the chute at the exit hole).
Output: Loose/files/jelly-bean-dispenser/cad/v0.4 (jellybee_v0_4.step, STLs, PRINT.md with the hardware table,
ASSEMBLY.md, section/plan, renders, viewer.html, review/ = each part rendered alone, sim/ = bean simulation + README,
motion-check.json).
- **Frame:** the tray has 3 posts; the deck screws onto them; the motor hangs under the deck on a hanger (plate + 4
  pillars). It runs with no shell. The shell is a skin (3 screws from below) that goes on before the deck module.
- **Crown:** jar collar + tube seat + guard in one gold part, 3 screws from the top. The tube now stands in the crown,
  12.8 mm above the deck; the deck's LEDs shine up through 18 holes in the crown.
- **Guard:** 50° each side of the exit (was 24°), square leading edge.
- **Pockets:** 16.6 x 10.9 (was 17.5), with a 3 mm ramp on the leading end. v0.3's "notches" were that ramp cut 90° wrong.
- **Exit and chute:** a pocket-shaped slot; a closed duct with straight walls that ends inside the shell; a gold spout
  on the tray; the dish is 16 mm tall now.
- **Deck:** 9 mm, flat underneath, holds the whole bearing. The disc sits on the bearing's inner race.
- **Rest position:** the firmware should stop the disc with the exit midway between two pockets (22.5° past a drop).
- **Hardware:** 16 inserts; M3 x 10 (13), M3 x 8 (6), M3 x 6 (1); 4 x M2 x 6 for the board. Insert size is assumed
  (4.0 hole); he wants to confirm insert and screw sizes before printing. His fit rule: +0.1 mm on holes.
- **Checks:** clash-clean; motion check clean over a full turn; every printed part rendered and looked at.
- **Simulation (Blender rigid bodies, sim/README.md):** found the narrow guard, the guard chamfer and the long pocket
  each caused double drops. As it stands: about 1 pocket in 9 gives two beans, in sim. 411 of 412 beans reached the dish.
- **Wrong in v0.3, found now:** the deck could not be lowered into the shell with the chute attached; the tray needed
  supports both ways up; the deck's bearing boss needed supports; the chute inserts broke into the disc recess.
- **Not verified:** print tolerances, insert size, bearing press fit, wiring lengths/connectors, torque with a full
  tube, light through the crown, real beans.
- **Speaker grille (his call, 2026-12-02):** a hexagon made of little hexagons: 37 holes, 4.4 mm across flats on a
  5.6 mm pitch, points up, 33.5 x 38.7 mm overall (review/grille.png).
- **Git (his ask, 2026-12-02):** everything is mirrored to the private repo morehavoc/jellybee (clone ~/repos/jellybee)
  by `sh Loose/scripts/jellybee-repo/sync.sh "message"`; run it at the end of every run that changes the project.
- **Motor stays hanging under the deck (his call, 2026-12-02),** provided it is strong enough. Checked by hand
  (cad/v0.4/STRENGTH.md): margins of 40x or more on weight and torque; gussets added to the hanger arms for stiffness.
  Open: motor heat near PLA; firmware should cut idle current.
- **Speaker rim (his ask, 2026-12-02):** the shell has a 4 mm locating rim behind the grille (40.3 bore, tapered
  outside, open at the top so it prints unsupported). The separate speaker_ring part is gone; hot glue holds the speaker.
- **Pre-print check pass (2026-12-02, his ask before a first mechanism print):** cad/v0.4/CHECKS.md, script
  `checks.py` (insert walls, screw lengths, tool access, assembly sweeps, overhangs, bean gaps). Changes from it: disc
  and guard gaps 1.0 mm (disc 9.5 thick), chute screws moved, hub 14 mm tall, pointed roof in the cone bore. Added
  `test_coupon.stl` (print first). Estimated torque margin with a full tube is only about 1.3-1.6x: test early.
  The first test print can be any filament; those beans get thrown away (his call).
- **Hardware measured (2026-12-03):** inserts are M3 x 4 (4 mm long, 3.81 pilot end); model holes stay 4.0, depths
  5.5-8.5. He has M3 x 4/6/8/10/12/20, a limited number of 6/8/10 (counts not taken), so every M3 x 10 position also
  takes an M3 x 12. No M2 self-tappers: the board sits on 1.8 mm pins and hot glue. Still to come: the break-beam LED's
  diameter and position.
- **Break-beam LED measured (2026-12-03):** 5.0 mm across, with an 8 x 0.75 mm collar at its base. The 5.6 hole stays.
  New part sensor_spacer (x2, 12 dia x 2.95): sits between the collar and the chute wall so the LED tip is flush inside.
- **Fit coupon results (2026-12-04, H2C, 0.20 mm):** bearing seat 16.1, insert hole 4.0, M3 clearance/counterbore, 5.6
  LED hole and the 16.6 x 10.9 bean pocket are all right (no two beans would stand in the pocket). The 5.1 rod bore
  printed 4.90-4.94 and his rod is 5.04: small holes print about 0.18 under, so sliding small bores get +0.3 (rod bore
  5.35, wire bore 1.95). Spacer rings replaced by sensor_saddle (his ask: less hot glue; LED position ~5 mm from the
  housing's end read off his photo). Print files: print-2 (rod test + saddles), print-3 and print-4 (mechanism).
  Open: what he meant about the LED bead pocket's depth.
- **LED pockets in the deck (his call, 2026-12-04):** locating only: 10.5 x 6.5, 2 mm deep, bead set in from below, wires
  flat along the underside, a blob of hot glue over the back holds it. The figure-eight pockets stay 3 mm (his earlier call).
- **Rod-bore test (2026-12-04):** 5.35 confirmed (spins freely with a little play); 5.25 slightly tight. Sensor saddles
  fit. Mechanism plates print-3 and print-4 are cleared to print (any PLA, a test).
- **Wiring and bench firmware (2026-12-04):** pin map and wiring plan in Loose/notes/jellybee-wiring.md (diagram in
  files/jelly-bean-dispenser/wiring/); bench-test firmware in Loose/scripts/jellybee-firmware/bench (serial console:
  `d N`, `run N`, `r`, `p`, `s X`...). Compiles; not run on hardware. For the test build he wants to spare inserts: 3
  are enough (hub + 2 hanger pillars), see ASSEMBLY.md.

## First test with real beans, and CAD v0.5 (2026-12-05)
His hand test of the printed v0.4 mechanism: pretty good, with some jams. Every jam was a bean caught between an
agitator arm and the edge of the guard. He broke the arms off and it ran much better. Not yet tested with a full tube.
- **His calls:** no agitator arms; make the cone's ribs triangles so a bean rides up them; make the guard a ramp from
  each end with a peak in the middle so beans roll off.
- **v0.5** (Loose/files/jelly-bean-dispenser/cad/v0.5; only `cone` and `trim_crown` changed, print-5-cone-and-crown.3mf):
  arms gone; 4 triangular ribs (7 wide, 2.8 proud); guard top ramps from 1.5 mm at each end to a 17 mm peak over the
  exit; plain cylindrical inner face at r 27. Assembly order unchanged (crown, then cone). A variant whose inner face
  followed the cone was tried and dropped: in simulation the ribs scissored beans against it about 30 times a run.
- **Why the simulation missed the jam (honest):** it drives the disc and cone at a fixed speed with unlimited force, so
  a wedged bean is shoved through, not stopped; and its beans are smooth ellipsoids with a guessed friction that slip
  out where real candy locks. I added a pinch detector (a bean pressed into a moving and a fixed part at once). Run on
  the as-printed parts it still did NOT reproduce his arm jam (0, 0 and 1 brief pinch in three runs). So: the simulation
  is useful for comparing pocket and guard geometry (doubles, fill, the chute), and is not a jam predictor. Real beans
  are the test for jams.
- Sticky-bean runs (friction 0.7) did not reproduce the arm jam either; details in cad/v0.5/sim/README.md. The print
  file also carries `cone_smooth` (no ribs) as a spare to try if a rib nips a bean against the guard.
- **Second hand test (2026-12-05 evening, printed v0.5 cone with triangular ribs + ramped guard):** a whole bag in the
  tube, hand-turned: no jams at all ("the cone with the triangles on it is perfect"). With only a few beans: one jam,
  cleared by reversing a little and going forward. His plan: detect the stop, wait, back up, shimmy, go forward. Drivers
  arrived 12-05. Next (12-06): wire the motor and driver, drive it, add the beam sensors; then print everything and do
  integration testing. Bench firmware v0.2 un-jams from the beam (see jellybee-wiring.md, Jam detection).
- **First motor-driven bench run (2026-12-08):** after fixing split motor coils (wiring sheet), the motor runs smooth and
  quiet at 9 V. Beans dispense, but the break-beam counted none: its holes sat too high in the chute. Chute v0.5b lowers
  the beam to 4.0 mm above the floor (cad/v0.5/print-6-chute-low-beam.3mf). He also wanted a counter-clockwise spin
  tested; 30 s run done, his bean count pending.

## 2026-12-12 design review
Both 40-pocket runs yielded 31 beans with no reported jam and zero detected beans. The 4 mm beam chute was printing at last report. Keep the ribbed cone and ramped guard. The low-fill hand jam is still worth testing.

Bench v0.4 source, not a new hardware test. A blind beam lets dispense() advance six pockets four times with three recovery cycles. Bound total travel per request, including recovery, and report unknown delivery on timeout. Keep approximate mode explicit. run N omits late events collected in finish() from its summary. Touching beans can register as one. Check raw pulse widths before the 1.5 ms filter, then compare bowl counts with logs for repeated singles and fives at three fill levels. Verify parking visually and test a blind sensor with an empty hopper before relying on automatic retries.

## Final print review 2026-12-12 after bench v0.12
Hold the full v0.5 set. Fresh build123d clash check returned no unexpected intersections. It excludes intentional fits and omits installed LED bodies, glue, wires, populated board details and fastener heads. Keep ribbed cone, ramped crown geometry, low beam chute, two saddles, motor mount, disc and dish. Real d 1/3/5 delivered 1/3/6. Secure all mounts before repeating.

- Deck top has 3 open post wells at radii 85/92 outside the 75 mm crown. Four hanger heads at 58.5 are covered. Crown has 3 open wells at 54.65 between tube and clear jar. Use removable matching covers. Deck recess depth 3.2 leaves only 0.2 above a nominal 3 mm head, so design retention before reprinting. Three underside shell screws recessed 5. Other drive and chute hardware internal.
- Tray includes posts and spout. Check perfboard 46 × 66 hole centres on 1.8 pins, loaded height, service loops and wire retention. USB cradle has no screw wells. Board 11.5 in 11.9 slot. 3 mm wall + nominal 0.3 gap + measured 0.5 socket setback. Test full seating with wall and board together and secure against plug force. Recess the plug shoulder if needed.
- Shell has three solids. Co-print white diffuser registered to shell. 20 tangent 10 × 6 pocket rectangles intersect in 18 pairs by separating-axis test, up to 3.62 mm near crossing. Re-space by arc length with one shared centre, reduce count as needed and use 2 mm locating depth. Verify actual beads. Rim at 330° over chute roof has (48.95 − 42) tan 35° − 2/cos 35° = 2.43 mm below deck at centre, less inward. Dry fit with wires before locking deck layout.
- Bee body and stripes overlap by 1306 cubic mm, wings and body by 18.4. Partition colours before slicing. Wire terminates at belly with no socket. Add blind socket for 1/16 inch brass.
- Use v0.12 in Loose/scripts, older repo bench copy says v0.4. Wiring note updated. Full power, LED and audio test outstanding.
- USB coupon result 2026-12-12: right-angle plug only seats with PCB 1–2 mm forward into wall. For v0.6 allow 2 mm shift, relieve inside wall for PCB and rails, add stop behind board against insertion force and retest assembled coupon.
- Print 8 is a standalone v0.6 USB prototype. Slide the socket into the wall opening first, lower the rear between the rails and press back against the stops. The existing 12.5 × 7 opening clears the 11.5 PCB in CAD. Confirm right-angle cable seating before integrating. Alternative SN74AHCT125N pack with sockets B0DXK7PWTN, US stock unverified.

## v0.6 review assembly
Open jellybee_v0_6.step. Use print 8 to check the USB fit. Install shell first, then insert the PD board socket first. Route rear leads through central channel. Secure board after fit test. Two open wire guides on tray. Dry fit real populated perfboard, cooler and harness before final assembly. Mounting centres 46 × 66 assumed.
15 shallow figure-eight pockets with shared centre, 16 rim pockets clear of exit sector. Co-print shell with diffuser and bee with all colour regions together. Cone includes M3×6 head relief. Brass nominal 167 mm including 10 mm at cone and 6 mm at bee. Verify depth before cutting. Print three deck caps face down and three crown plugs separately. Secure with a removable dab of adhesive outside the candy area so none can come loose. Check seating and pull-off before gift. No physical validation of caps, populated board, wiring or final cable yet. Review model omits loose hardware, cables and individual LEDs.
- USB coupon 8 nearly perfect with right-angle cable. Added 1 × 1 mm lip along full 12.5 mm lower outer edge, flush with outside, nominal 0.30 mm clearance to PCB. Fit with plug before gluing. Print 9 optional. STEP wing colour verified after reimport.
- 2026-12-12 Correction: crown includes bean-contact guard. Use PLA Pure Apricot throughout 11+12 including dish and caps. Tray includes spout and also needs Pure or separate contact insert. Supersedes Silk+ Gold assignments.

## Next assembly steps — December 14
- [ ] Confirm the 50 × 70 mm perfboard mounting-hole spacing when it arrives.
- [ ] Jaws to provide the wiring diagrams and perfboard layout before soldering.
- [ ] Assemble and test the electronics.
- [ ] Before gluing, dry-fit the 15 front LEDs and check the figure eight in normal room light at several brightness levels. Check both loops and the crossing for dim patches and hot spots. v0.6 leaves 6 mm of white PLA at the pockets versus 1.5 mm intended. Decide on changes only after testing.

## December 18 assembly
All prints complete. Bare perfboard and USB trigger fit, stack dry-fit looks good. Ramp visually aligned, bean passage untested.
- [ ] Dry-fit populated board under deck, speaker and motor. Leave corner pads clear. Keep USB trigger loose and shell harness detachable.
- [ ] Meter the 9 V trigger and set the unloaded buck to 5.0 V before connecting loads.
- [ ] Wire controller, buffer and front LEDs. Test the shell alongside the tray before glue. Motor supply disconnected for the temporary diffuser sketch.
- [ ] Restore bench firmware for mechanism testing. Route the harness clear of moving parts.
- [ ] Final assembly after light test. Remove deck, seat shell, insert trigger socket first, reconnect harness and refit deck. Test ramp with beans.

## Sound settings · 2026-12-20

Christopher wants volume and mute on the production configuration page. Use the fourth bench level (6400 peak for the sine test) as the starting reference for normal playback. He prefers louder if clean. The speaker sounded fuzzy during notes. Compare the same level at 48 kHz before raising it. Recheck with the speaker mounted.
Suggested behavior is a volume slider, a separate mute switch that retains the selected volume, and a preview button. Persist both settings across restarts and apply mute before any startup sound.

## Production firmware 1.0.0-rc1 · 2026-12-21
Loose/scripts/jellybee-firmware/jellybee (README inside). Built by an Opus agent from the bench v0.12, chime and diffuser code; compiles, not flashed. Wi-Fi setup AP "Jellybee-Setup" with captive portal, http://jellybee.local, web page with dispense and settings, REST, MCP at /mcp, webhook (Beeminder or JSON), OTA upload, LEDs, chime with volume/mute/preview, 8.5 V refusal. Defaults: daily cap 30, per-call max 10, volume 50, brightness 40. Key handed once to the first browser that opens the page.
- Claude review: auth on every state-changing endpoint, secrets never returned, caps enforced under a lock, page escapes history text, webhook verifies TLS against pinned roots. Accepted risks: first-browser key claim; in setup-AP fallback (saved Wi-Fi failing) anyone nearby can change the Wi-Fi without the key; CORS open (the key protects, not the origin).
- Outside review still owed: Ollama out of monthly usage and Codex declined the security review, 2026-12-20.
- First hardware run: d 1/3/5 bowl counts with Wi-Fi busy (step timing), D0 voltage reading vs meter (else every dispense refuses), free heap during the first Beeminder post, LED order.
