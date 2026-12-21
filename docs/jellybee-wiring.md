# Jellybee wiring

Thread t-770afzny. Reviewed 2026-12-12 against Loose/scripts/jellybee-firmware/bench/bench.ino v0.12. Motor, UART and beam tested. Final PD/buck, lights, voltage sense and audio still need integrated testing.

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
| D0 | 0 | Spare on assembled board (J18 open). Optional input-voltage sense (divider from the 9 V rail: 100 k to 9 V, 10 k to GND, 100 nF to GND, scale reading ×11) | no |
| D1 | 1 | Break-beam receiver, signal wire | **yes** |
| D2 | 2 | LED string data (through a 330 ohm resistor) | no |
| D3 | 21 | TMC2209 EN (LOW = motor on) | **yes** |
| D4 | 22 | TMC2209 STEP | **yes** |
| D5 | 23 | TMC2209 DIR | **yes** |
| D6 | 16 (TX) | TMC2209 UART, through a 1 k resistor to the PDN/UART pin | **yes** |
| D7 | 17 (RX) | TMC2209 UART, straight to the PDN/UART pin | **yes** |
| D8 | 19 | Amp BCLK | no |
| D9 | 20 | Amp LRC | no |
| D10 | 18 | Amp DIN | no |
| 3V3 | | TMC2209 VIO (logic supply), receiver red and emitter via 1.33 kΩ | **yes** |
| 5V | | From the buck converter in the final machine; from USB on the bench | |
| GND | | Common ground with everything | **yes** |

D6 and D7 share the driver's RX node as detailed below. StallGuard is read over Serial1. No DIAG input needed. The emitter red lead requires 1.33 kΩ in series.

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
| PDN/UART | D7 direct, D6 through 1 k. Proven on the bench 2026-12-12: StallGuard jam detection and recovery depend on it |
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
- **Dim the emitter or the beans are invisible to it (2026-12-12):** plain Jelly Bellies pass enough infrared to read
  "clear". A series resistor in the emitter's red lead fixed it. Bench-proven: **1 k + 330 ohm (1.33 k)** gave
  96-100% detection under motor power (0/5 with none, 2/5 at 220-330 and 500 ohm, 5/5 at 1 k). For the final machine
  use one 1.33 k resistor (or 1 k + 330) between 3V3 and the emitter's red wire. The beam holes sit low in the chute
  (lens 1.5-6.5 mm above the floor) and the sensor bodies mount in the printed saddles on their mounting holes.

## LED string, amp (final machine only)
- WS2812B fairy string: 5 V and GND from the buck, data from D2 through 330 ohm; a 1000 uF capacitor across 5 V and
  GND at the start of the string. Target cap of 1.5 A is unimplemented. Check combined load with motor, Wi-Fi and sound. Plan a 5 V AHCT buffer before the data resistor for reliable logic levels. D2 → buffer → resistor → figure-eight DIN, then figure-eight DOUT → removable rim DIN. Share ground and feed both sections from 5 V. CAD has 15 front + 16 rim positions in v0.6. See [LED wiring guidance](https://learn.adafruit.com/adafruit-neopixel-uberguide/best-practices).
- MAX98357A: VIN 5 V, GND, BCLK D8, LRC D9, DIN D10, speaker on the screw terminals. Leave GAIN and SD unconnected.

## Connectors, so the deck module lifts out
Motor (4-pin, at the motor), break-beam pair (JST leads they came with), rim LEDs (3-pin JST), speaker (2-pin), figure-eight
LEDs (3-pin JST). Leave about 10 cm of slack on each.

## Not designed yet
The hole-by-hole perfboard layout, and cable clips in the CAD. They come after the bench test.

## Jam detection on v0.12
StallGuard over UART drives escalating recovery. The beam counts drops including recovery drops. Last d 1, 3, 5 delivered 1, 3, 6. Check bowl counts separately from logs.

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

## V1.3 UART header
The factory BIGTREETECH V1.3 labels PDN_UART as RX, fourth from EN just after MS2. D7 direct and D6 via a separate 1 kΩ both go to RX. Leave TX open (R10 NC). [Pinout](https://raw.githubusercontent.com/bigtreetech/BIGTREETECH-Stepper-Motor-Driver/master/TMC2209/V1.3/Schematic/TMC2209-V1.3-Pin.jpg)

## v0.6 checkout wiring
- [SN74AHCT125N](https://www.ti.com/lit/ds/symlink/sn74ahct125.pdf) DIP. Pin 14 to 5 V, 7 to GND, 100 nF directly across those pins. Pin 1 low, D2 into 2 with 10 kΩ pulldown, 3 through separate 330–470 Ω near first DIN. Tie 4, 10, 13 high and 5, 9, 12 low. Leave 6, 8, 11 open.
- Feed the rim through a detachable 3-wire connection from figure-eight DOUT and shared 5 V/GND. Allow 1000 µF ≥10 V at the string and 100 µF ≥16 V at VM. Check polarity. Verify 9 V trigger and 5 V buck with a meter before loading. Disconnect external XIAO 5 V feed before using onboard USB. Keep grounds common.
- Optional sense divider revised to ×11 for extra headroom. Do not use the old ratio. Check rails, peak load, audible noise and buck temperature with simultaneous motor, lights, chime and Wi-Fi before enclosure. Limit brightness and volume to measured margin.

## LED chain as mounted (Christopher, 2026-12-21, counts not yet confirmed)
One 50-LED fairy string, in chain order:
1. LED 0: skipped (unused).
2. Rim (glows up into the tube): starts with the first LED to the right of the ramp, as seen from the ramp, and goes all the way around the circle. CAD has 16 rim pockets.
3. Two unused LEDs.
4. Figure eight (front of the infinity symbol): starts top left, goes down, crosses to the centre one, then the right loop. Confirmed front numbering starts at the top of the left loop. LED 3 (chain index 21) is shared. Chase 1–10, 3, 11–15, then 1. See Loose/files/t-770afzny/led-mounted.png. CAD has 15 front pockets.
5. Leftover LEDs at the end: he will report how many, which confirms the counts. If the counts are 16 and 15, 16 are left over.
Firmware keeps these as constants plus a figure-eight path table so the counts can change without code changes.
