# Jellybee v0.3: printable parts, orientation, fits

STEP: jellybee_v0_3.step (named bodies). STLs: one per part. Sizes in mm. Hardware: M3 heat-set inserts (kit) and
M3 screws, M2 x 6 self-tappers for the main board, 1/16 in brass rod (guard pins, bee wire), one 5 mm rod cut to 40 mm.

| Part | Filament | Print orientation | Hardware / notes |
|---|---|---|---|
| shell + diffuser_lemniscate | Matte Charcoal + **White** (one multi-material print) | upright, as modelled | The white figure eight must print in the same job: it is what holds the two charcoal islands inside the loops. 6 corner columns, each with an insert at the bottom (tray) and at the top (deck). Honeycomb grille, chute opening and USB-C opening print without support (small bridges). 20 LED pockets on the back of the eight. |
| trim_plinth (= service tray) | Silk+ Gold | upside down (show face on the bed) | 6 x M3 x 12 up into the shell columns. Carries the motor bracket (4 x M3 x 10 up into its feet), the main-board standoffs and the PD cradle. Supports: none (hollow underside faces up). |
| motor_mount | PLA (any) | plate on the bed (upside down) | 4 x M3 x 8 into the motor face; 4 inserts in the pillar feet. |
| deck | PLA Pure Absolute Black | bean side up | 6 x M3 x 12 counterbored down into the columns. Inserts underneath: 2 for the chute ears. 18 rim-LED pockets (10 x 6 x 3, open underneath). 625 seat from the top with a shoulder; the boss under the deck needs no support. 2 pin holes for the guard. |
| disc | PLA Pure Apricot | pockets/lead-ins up, hub up | 1 radial insert in the hub + M3 x 6 set screw onto the rod. The thrust boss underneath is 0.5 mm, prints fine. |
| cone | PLA Pure Apricot | base on the bed | The D-bore slides over the hub (keyed). Arms are horizontal 3 x 3 bars: print with tree supports under the arms, or turn them down 45° if supports leave marks. |
| guard | PLA Pure Apricot | upside down (top on the bed) | 2 brass pins (1/16 in, about 8 mm) through the legs into the deck. |
| chute | PLA Pure Absolute Black | on its side (one wall on the bed) | 2 ears, M3 x 8 up into deck inserts. 5.6 mm holes for the break-beam domes (modules hot-glued on). |
| trim_collar | Silk+ Gold | slot up | 3 inserts underneath; M3 x 10 up through the deck. |
| speaker_ring | Matte Charcoal | flat | Speaker + ring hot-glued to the grille (his call). |
| bee_body / bee_stripes / bee_wings | Yellow / Black / White | belly down, multi-material | Glued onto the brass wire in the cone tip. |
| trim_dish | Silk+ Gold, or the brass bowl | | |

## Fits (clearances used in the model)
| Pair | Fit |
|---|---|
| Acrylic tube in the deck groove | +0.6 radial each side, 3 deep (the tube flexes oval) |
| Jar in the collar slot | 7 mm slot for 3 mm glass (loose, like the wooden base), 10 deep |
| Disc in the deck recess | 0.8 radial; the disc floats 2 mm above the recess floor, carried by the bearing |
| 625 bearing in the deck | 16.1 bore (light press in PLA; ream if tight), shoulder under the outer race only |
| Disc bore on the 5 mm rod | 5.2 (the set screw takes up the play) |
| Cone D-bore over the hub | +0.2 all round, +0.3 deep |
| Heat-set inserts | 4.0 x 5 deep holes; M3 clearance 3.4; counterbores 6.2 x 3.2 |
| Rod in the deck boss | 10 mm hole (no contact; only the bearing touches the rod) |
| Brass pins | 1.7 holes for 1/16 in (1.59) rod, glue optional |

## Checked vs not checked
- Checked in CAD: every part is one solid except the shell (2 islands, held by the white eight in the same print);
  the clash check is clean across all parts; the drive stack (motor 10–50, coupler 60.5–85.5 with 12.5 / 12 mm
  engagement, bearing 88.5–93.5, disc 94–104, hub to 114, rod 73.5–113.5).
- Not checked: real print tolerances on his H2C, the PLA bearing press fit, whether the cone arms need supports,
  the wire lengths, the motor torque with a full tube, and the beans actually metering. Test print first: deck,
  disc, cone and guard, then turn the rod by hand with real beans.
