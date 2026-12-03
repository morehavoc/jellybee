# Jellybee v0.4: is the hanging motor strong enough?

Hand calculations, not tests. PLA taken as 50 MPa along the layers, 20 MPa between layers, stiffness 3000 MPa.

**Loads on the hanger**
- Motor + coupler + rod: about 0.3 kg, so 3 N hanging. A hard knock (5 g) makes that 15 N.
- Motor torque: 0.45 N·m at most (the motor's holding torque). Shared by 4 pillars 58.5 mm from the axis: 1.9 N sideways each.
- The beans' weight does not come here. It goes disc -> bearing -> deck -> posts.

| Where | Load | Stress or force | Limit | Margin |
|---|---|---|---|---|
| Arm, bending under the weight (13 x 4 mm, 26 mm long, before the gusset) | 0.75 N each | 0.6 MPa | 50 MPa | about 90x (18x in a 5 g knock) |
| Pillar, bending from torque (11 mm round, 34 mm long, between layers) | 1.9 N each | 0.5 MPa | 20 MPa | about 40x |
| Insert in each pillar top, pull-out | 0.75 N (4 N in a knock) | | 300 N or more is typical for an M3 insert in PLA | 75x or more |
| Motor screws, M3 x 8 into the motor's own threads | 3 N across 4 | | far above | |

**Stiffness**
- Torque twists the hanger by about 0.01° (a motor step is 1.8°), so the disc position is not affected.
- Bare 4 mm arms would let the motor bounce at about 110 Hz, which a stepper can excite as a buzz. Each arm now has
  a gusset up into its pillar (3.5 mm thick, 22 mm tall), which makes the arms roughly 30 times stiffer.

**Not covered:** fatigue, heat (the motor case can reach 50-60 °C if run at full current for long, near where PLA
softens; the firmware should cut the current when idle), and a real drop. If the motor runs warm in testing, print
the hanger in PETG or PLA Tough+.
