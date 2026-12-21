# Jellybee 16 · Assembly and wiring

**Superseded for the board build by revision D (2026-12-19):** `Loose/files/jelly-bean-dispenser/wiring/Jellybee-build.pdf` (every part placed by hole, every jumper with holes and cut length) and `Jellybee-cuts.csv`. The pin map below still holds; the ASCII placement does not.

Dry-fit the bare board first. The four 1.8 mm pins locate the 2.25 mm holes. Leave the corners free of solder and check clearance under the board before securing anything. Check the USB plug with the shell seated.

## Placement plan

Component side up, long edge horizontal as photographed. This is a suggested layout. Dry-fit the actual headers and check overhead clearance with the speaker and motor installed before soldering. The CAD uses a 12 mm component envelope. Keep the large electrolytics off the board near their loads. Use insulated jumpers between isolated pads.

```
  70 mm
  o----------------------------------------o
  | USB ← XIAO       UART 1k     TMC2209   | → motor
  |       D1 → beam              VM + cap  |
  |                                        | 50 mm
  |       AHCT125     amp        power in  |
  |       ↓ DIN       ↓ audio    buck leads|
  o----------------------------------------o
```

Orient XIAO USB towards an accessible edge. Keep the buck adjustable and insulated. Leave service loops for the deck. Keep motor wiring away from the beam signal.

## Power

```
USB-C PD 9 V ─┬── TMC VM ── 1000 µF 50 V (+ to VM, − to GND)
              └── MP1584 IN+
                   OUT+ 5 V ─┬── removable link → XIAO 5V
                             ├── MAX98357A VIN
                             ├── AHCT125 pin 14
                             └── front + rim LEDs, 1000 µF across 5 V/GND
XIAO 3V3 ─┬── TMC VIO
          ├── receiver red
          └── 1 kΩ + 330 Ω in series → emitter red
```

Common ground to trigger, both buck negatives, XIAO, both driver grounds, both sensor black leads, buffer, amp and both LED sections. Use separate power leads for motor and lights. With loads disconnected verify 9 V first, then adjust the buck to 5.0 V. Remove the XIAO 5 V link before connecting its USB. Power down before changing connections.

## Signal wiring

```
XIAO top view · USB up
 optional sense  D0   5V   removable link
 receiver white  D1   GND  common
 AHCT pin 2      D2   3V3  logic supply
 driver EN       D3   D10  amp DIN
 driver STEP     D4   D9   amp LRC
 driver DIR      D5   D8   amp BCLK
 via 1 kΩ        D6   D7   direct
                  └───┘
             both to driver RX
```

- BTT TMC2209 V1.3 uses RX for UART. Leave TX, MS1 and MS2 open. Keep the bench motor connections B2 red, B1 blue, A1 green, A2 black. Leave emitter white disconnected.
- AHCT125 DIP, notch up, pin 1 top left. Connect 1, 5, 7, 9, 12 to ground and 4, 10, 13, 14 to 5 V. Put 100 nF between 14 and 7, 10 kΩ from 2 to ground. Leave 6, 8, 11 open.
- Pin 3 → separate 330–470 Ω at first DIN → 15 front LEDs → detachable 3-wire connector → 16 rim LEDs. Include 5 V and ground in the connector.
- Amp speaker outputs go to the two speaker leads. Leave SD and GAIN open. Optional sense uses 9 V → 100 kΩ → D0 with 10 kΩ and 100 nF separately from D0 to ground.

## Checkout

- [ ] Verify power and polarity, then test motor, UART and beam with the beam clear at startup.
- [ ] Test lights at low brightness first. Check the figure eight under room lighting before glue.
- [ ] Test audio and simultaneous load. Check 5 V stability and buck temperature before closing.

- 2026-12-20 Christopher tested the LEDs behind the white diffuser and approved the result.
