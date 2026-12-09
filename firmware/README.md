# jellybee-firmware

Firmware for the Jellybee dispenser (thread t-770afzny). Board: Seeed XIAO ESP32-C6. No schedule runs anything here.

- `bench/bench.ino`: bench-test firmware v0.2 (adds: un-jams itself when no bean comes for 3 pockets, by backing up,
  shimmying and going forward, up to 3 tries; optional driver UART to set the current and print the load reading).
  Was v0.1: Turns the disc from the stepper and counts beans through the
  break-beam, over a USB serial console (115200). No WiFi, LEDs or sound. Commands are listed at the top of the file.
  Compiles clean; **not yet run on hardware**.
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
