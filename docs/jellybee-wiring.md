# Jellybee wiring

Thread t-770afzny. Written 2026-12-04. **Nothing here has been wired or powered yet**: it is the plan, from the parts'
published pinouts. Check each connection against the board's own silkscreen before power goes on.

Diagram of the bench test: Loose/files/jelly-bean-dispenser/wiring/bench-wiring.png

## Where the pins are on the XIAO (top view)
The top of the board has no pin labels. Hold it with the metal can and USB-C socket facing you, USB-C pointing up
(checked against Seeed's front pinout drawing, 2026-12-08):

| Left edge, from the USB end | Right edge, from the USB end |
|---|---|
| D0 | 5V |
| D1 | GND |
| D2 | 3V3 |
| D3 | D10 |
| D4 | D9 |
| D5 | D8 |
| D6 | D7 |

## Pin map (XIAO ESP32-C6): the final machine
All 11 header pins are used.

| XIAO pin | GPIO | Goes to | Used in the bench test |
|---|---|---|---|
| D0 | 0 | Input-voltage sense (divider from the 9 V rail: 100 k to 9 V, 33 k to GND) | no |
| D1 | 1 | Break-beam receiver, signal wire | **yes** |
| D2 | 2 | LED string data (through a 330 ohm resistor) | no |
| D3 | 21 | TMC2209 EN (LOW = motor on) | **yes** |
| D4 | 22 | TMC2209 STEP | **yes** |
| D5 | 23 | TMC2209 DIR | **yes** |
| D6 | 16 (TX) | TMC2209 UART, through a 1 k resistor to the PDN/UART pin | no |
| D7 | 17 (RX) | TMC2209 UART, straight to the PDN/UART pin | no |
| D8 | 19 | Amp BCLK | no |
| D9 | 20 | Amp LRC | no |
| D10 | 18 | Amp DIN | no |
| 3V3 | | TMC2209 VIO (logic supply), both break-beam modules' red wires | **yes** |
| 5V | | From the buck converter in the final machine; from USB on the bench | |
| GND | | Common ground with everything | **yes** |

The UART pins let the firmware set the motor current (and cut it when idle) and read the driver's stall signal. The bench
test does without: the current is set with the driver's little screw, and the firmware switches the driver off when idle.

## Power
- **Final:** USB-C PD trigger board set to 9 V -> TMC2209 VM (motor supply), and -> MP1584 buck set to 5.0 V -> XIAO 5V
  pin, LED string 5 V, amp VIN. Set the buck to 5.0 V with a meter **before** connecting anything to it.
- **Bench:** the XIAO runs from its own USB cable (that is also the serial console). The motor supply goes only to the
  TMC2209's VM and GND. Use the bench supply set to **9.0 V with the current limit at 2.0 A**: the same voltage and budget
  as the real machine (his call, 2026-12-04). Note what the supply shows while the disc turns under a full tube.
- Join the grounds: motor supply GND, driver GND and XIAO GND must all be connected.
- Put a 100 uF (or larger) electrolytic capacitor across VM and GND right at the driver. Without it, voltage spikes
  can kill the driver.
- **Never plug or unplug the motor while the driver has power.** That is the other way these drivers die.

## TMC2209 (BigTreeTech V1.3)
| Driver pin | Goes to |
|---|---|
| VM, GND (motor side) | motor supply + and - (with the capacitor) |
| VIO (may be marked VDD), GND (logic side) | XIAO 3V3, XIAO GND |
| EN | XIAO D3 |
| STEP | XIAO D4 |
| DIR | XIAO D5 |
| MS1, MS2 | leave unconnected: the board pulls them low, which should give 8 microsteps (1,600 steps per turn) |
| PDN/UART | bench: leave unconnected to start. Optional second step (and the final machine): D7 direct, D6 through 1 k |
| B2 | motor red |
| B1 | motor blue |
| A1 | motor green |
| A2 | motor black |

- **Motor coils (17HS16-2004S1), from StepperOnline's product page (read 2026-12-08):** A+ black, A- green, B+ red,
  B- blue; 1.3 ohm per phase. So black + green are one coil and red + blue the other. The page does not give the order of
  the colours across the 4-pin connector, so wire by colour, not by position. Confirm with a meter: the two wires of one coil show a few ohms between them. If the motor only buzzes, a
  coil pair is split across the two outputs. If it turns the wrong way, type `dir` in the console.
- **Current:** set with the screw on the driver while measuring Vref (screw to GND). By BigTreeTech's formula the RMS
  current is about 0.71 x Vref. Start at **Vref 1.4 V (about 1.0 A)**. If the disc stalls with a full tube, go up
  towards 1.8 V (about 1.3 A). The motor is rated 2 A; lower runs cooler.
- **Check the microstepping:** type `r`. The disc should make exactly one turn. If it makes a half or a quarter turn,
  type `spr 3200` or `spr 6400` and try again.

## Break-beam pair (Treedix, 3 wires each)
- Both modules: red -> XIAO 3V3, black -> GND. Run them at 3.3 V so the signal can never put 5 V on a pin.
- One of the two is the receiver; its white wire -> XIAO D1. The other's white wire is not used (if it has one that
  does anything, leave it unconnected). To find the receiver: with both powered, the receiver's white wire changes
  level when you block the beam; type `beam` in the console and wave a finger through. If nothing changes, swap which
  white wire goes to D1.
- The firmware uses the pin's built-in pull-up and learns the "clear" level at power-up, so it does not matter whether
  the module pulls high or low. **Keep the beam clear when the board starts.**

## LED string, amp (final machine only)
- WS2812B fairy string: 5 V and GND from the buck, data from D2 through 330 ohm; a 470-1000 uF capacitor across 5 V and
  GND at the start of the string. Firmware caps the LEDs at about 1.5 A.
- MAX98357A: VIN 5 V, GND, BCLK D8, LRC D9, DIN D10, speaker on the screw terminals. Leave GAIN and SD unconnected.

## Connectors, so the deck module lifts out
Motor (4-pin, at the motor), break-beam pair (JST leads they came with), rim LEDs (3-pin JST), speaker (2-pin), figure-eight
LEDs (3-pin JST). Leave about 10 cm of slack on each.

## Not designed yet
The hole-by-hole perfboard layout, and cable clips in the CAD. They come after the bench test.

## Jam detection (2026-12-05, after his full-bag hand test)
- A stepper's current does **not** jump when it stalls: the driver holds the coil current constant either way, and the
  motor just skips steps. So "watch the current" does not work the way it does for a DC motor.
- **Primary method (no extra parts):** the beam. If the disc has turned 3 pockets and no bean has fallen, the firmware
  stops, backs up 20 degrees, shimmies three times and goes forward again; after 3 tries it reports "empty or jammed".
  This is in bench firmware v0.2 (`dry N` sets the pocket count).
- **To try on the bench:** the TMC2209's own load reading (StallGuard) over the UART wires (`uart`, then `sg`). It
  senses load from the motor's back-voltage, which is weak at our slow speed (about 10 rpm), so it may not show a stall
  clearly. The `sg` command prints the reading so we can see.
- **If neither is enough:** a magnet on the disc and a hall sensor in the deck would tell the firmware directly
  whether the disc turned. Not designed.

## Bench log
- 2026-12-08: first powered moves (9 V, Vref 1.2 V) turned clockwise but rattled; at 30 deg/s it only rocked back and
  forth; no speed was smooth, with firmware v0.2 or v0.3. That pattern points at the motor wiring (a coil pair split
  across the driver's two outputs, or one coil wire not making contact), not at the firmware. Checks: coil pairs by
  colour (black+green on M1A/M1B, red+blue on M2A/M2B), then breadboard contacts.
- 2026-12-08: found it. His driver's motor pins are labelled B2, B1, A1, A2 (A1/A2 one output, B1/B2 the other). He had
  B2 red, B1 black, A1 green, A2 blue: each output had one wire from each coil. Fix: swap black and blue, giving
  B2 red, B1 blue, A1 green, A2 black.
- 2026-12-08 (later): rewired as above, all four speeds smooth and quiet, clockwise. Beam sensor on D1 switches cleanly
  between clear and blocked with a finger. The first diagram was at fault: it named the motor pins M1A/M1B/M2A/M2B,
  which are not the labels on his board (B2, B1, A1, A2), and showed coils, not a colour per pin. Diagram and table
  now give one colour per labelled pin, as proven on the bench.
- 2026-12-08 (beans): `d 5` turned more than a full turn; he saw beans come out but the beam counted 0. A 30 s
  counter-clockwise spin (five turns) also counted 0. Cause, from the model: the beam holes were at mid-height of the
  duct (lens 4.4-9.4 mm above the floor) and a bean is 8.5-9.4 thick, so light passed over it. Chute changed: beam
  centre 4.0 mm above the floor (print-6-chute-low-beam.3mf). Firmware v0.4: 6 dry pockets before it un-jams.
- 2026-12-08 (direction test, about 1.5 in of beans, 60 deg/s, 40 pockets each): 31 beans clockwise, 31 counter-clockwise,
  no jams. Earlier counter-clockwise run with fewer beans: 39. Direction does not matter; staying clockwise.
