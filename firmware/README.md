# jellybee-firmware

Firmware for the Jellybee dispenser (thread t-770afzny). Board: Seeed XIAO ESP32-C6. No schedule runs anything here.

- `bench/bench.ino`: bench-test firmware v0.2 (adds: un-jams itself when no bean comes for 3 pockets, by backing up,
  shimmying and going forward, up to 3 tries; optional driver UART to set the current and print the load reading).
  Was v0.1: Turns the disc from the stepper and counts beans through the
  break-beam, over a USB serial console (115200). No WiFi, LEDs or sound. Commands are listed at the top of the file.
  Compiles clean; **not yet run on hardware**.
- `spin/spin.ino`: first-spin test (2026-12-20). Bench v0.12 plus a one-time autorun at power-up on main power, so the
  motor can be tested without USB attached: 10 s wait, driver UART at 1000 mA (motor stays off if UART fails), one
  pocket, 3 s pause, one full turn, motor off.
- `jellybee/`: **production firmware 1.0.0-rc14** (2026-12-21). The installed gift build includes a short reverse before dispensing, automatic recovery based on motor load or missed drops, manual De-jam in Debug, a light guide, and REST and MCP help. See
  `jellybee/README.md` for build, flash, setup, API and MCP.
- Wiring: `Loose/notes/jellybee-wiring.md` (pin map for the final machine too).

Build and flash (arduino-cli with the `esp32:esp32` core 3.x, already on jaws-mini):
```
arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32C6 --build-path /tmp/jb-bench bench
arduino-cli upload  --fqbn esp32:esp32:XIAO_ESP32C6 --build-path /tmp/jb-bench -p /dev/cu.usbmodemXXXX bench
arduino-cli monitor -p /dev/cu.usbmodemXXXX -c baudrate=115200
```
Dependency: the `TMCStepper` library (`arduino-cli lib install TMCStepper`, 0.7.3 installed on jaws-mini). No secrets, no env keys.

Next: the real firmware (WiFi setup, web page, REST, MCP, LEDs, chime, Beeminder webhook, OTA) per
`Loose/notes/jelly-bean-dispenser.md`, once the bench test shows the mechanism works.

- `console.py`: sends console commands over USB serial and prints the replies, so Jaws can drive the bench test when
  the XIAO is plugged into jaws-mini: `uv run --with pyserial python console.py cfg "r@8"`.

Status 2026-12-08: bench v0.2 is flashed on the XIAO (ESP32-C6, MAC cc:8d:a2:f3:d5:cc, /dev/cu.usbmodem21101 on jaws-mini)
and answers `cfg`. Motor not yet powered.

Status 2026-12-08 (later): first powered turn (v0.2, 9 V, Vref 1.2 V) went clockwise but rattled. v0.3 flashed: waits
300 ms after switching the driver on before stepping (StealthChop tunes at standstill), schedules steps on a fixed
clock, polls serial by time, and adds `t N` (turn N degrees). Speed sweep 30/60/120/240 deg/s run; his observations pending.

## v0.5 ramp test (2026-12-12)
Supersedes the v0.2/v0.3 behavior above. Confirm the XIAO port before uploading and keep the path clear during boot. Leave motor power off. Use JB_PORT with console.py cfg "trace@32". Drop five separated beans down the ramp. Expect five pulses >=1500 us and a clear ending. If silent, repeat with a finger. Trace is separate from normal totals.
Only after agreement, power the motor and compare bowl vs "run 8@12", then "d 1@10" and "d 5@14" separately. Stop on mismatch. d accepts 1..40, limits travel including parking to N+3 pockets and stops after six dry pockets by default. No automatic recovery. Fixed travel commands remain independent. run includes late detections in total only.

## v0.6 continuous bench test
After uart at default speed and direction, sg5 commands 8000 forward microsteps with no pauses between turns. Keep clear throughout, including automatic recovery. A rolling 15-reading mean below 64 triggers one 88-step reverse and resume. A second trip or zero load reading ends the run. Any serial input stops it. No compensation for missed steps or reverse. Compare detected total to bowl count. Ordinary sg and d commands have no automatic reverse.

## v0.7
sg5 stores up to 512 completed pulses and prints raw start and width in microseconds relative to run start after motor shutdown. Check total pulses, dropped edges and pending blockage before interpreting. Counting still requires 1500 µs.

## v0.8
sg5 escalates anti-jam across trips in one run: level 1 = 20 deg reverse and resume, level 2 = shimmy (three 5 deg back-and-forth cycles), level 3 = 90 deg back, pause, return forward and resume, level 4 = stop and report "jammed solid: needs a hand". End line reports jamlevel instead of reverse. Everything else unchanged.

## v0.9
Same escalator as v0.8, plus: a full clean rotation (1600 forward steps without a trip) resets the anti-jam ladder back to level 1, so a later jam reclimbs instead of stopping. Hard cap of 8 jam trips per run; the 9th stops with "too many jams in one run". End line now reports trips too.

## v0.10
d N now has StallGuard watching and the escalating anti-jam (shared recoverJam: 20 deg reverse, shimmy, 90 deg back-and-return): each dispense starts at level 1, a full clean rotation resets the ladder, the run calls "jammed solid" after a level-3 failure or 6 trips. Beans falling during recovery count in the total but not the stop decision. Without UART it dispenses plain with no recovery. sg5 unchanged in behavior, shares recoverJam.
v0.10 fix: the dispense StallGuard window wasn't zeroed between turns, so trips at sums 340/40/-12/8 were false jams; memset it per segment. First d tests: d 1 exact, d 3 and d 5 climbed the ladder fine mechanically but overcounted by one from recovery beans after false trips.

## v0.11
recoverJam returns beans counted during recovery, and d counts them toward the request (a bean knocked loose while clearing is delivered, so it counts).

## v0.12
Jam trip lowered from a 64 to a 60 rolling mean (sum < 900): his call that the window was too twitchy after low-hopper drag fired it. Beam pulse floor lowered from 1500 to 1000 us (a 1014 us pulse in sg5-06 and a shimmy miss in d-20261212-04 were real grazing beans). Short pulses and lost edges now print and appear in the d summary.
Temporary diffuser/diffuser.ino uses the ESP32 core RMT driver, no extra library. Build as above using diffuser and /tmp/jb-diffuser. Disconnect motor supply and isolate external XIAO 5 V during USB programming. Run with regulated LED power and common ground. Cycles a chase, four white levels and amber. Restore bench afterwards.

Temporary speaker/speaker.ino uses ESP_I2S from the same Arduino core. Build and upload as above substituting speaker for bench and /tmp/jb-speaker for /tmp/jb-bench. Main power disconnected and J removed for USB. Unplug USB before restoring J and main power. Motor supply stays disconnected. Three ascending notes every five seconds, cycling through peak amplitudes 6400, 9000 and 12800 at 48 kHz, both channels identical, LEDs idle.

steady/steady.ino uses the same wiring and isolation as speaker. Compile and upload using steady and /tmp/jb-steady. A precomputed 660 Hz tone at 6400 peak plays for two seconds with fades, then two seconds of digital silence. Listen for ticks during the sustain and gaps.

chime/chime.ino uses the steady test setup with sketch chime and /tmp/jb-chime. Precomputes the original three notes at 6400 peak before starting audio. Repeats every five seconds at 48 kHz.
Run python3 tests/recovery.py from the firmware root with a C++17 compiler to simulate motor recovery without hardware.
