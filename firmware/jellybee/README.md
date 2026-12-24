# Jellybee firmware 1.0.0-rc17

The assembled board leaves J18 (D0) open. Keep HAS_VSENSE false. Voltage and power.ok are null, and the low-voltage warning and cutoff described below apply only to builds with a wired divider. Use the tested 9 V supply. The motor driver UART check remains active.

Production firmware for the Jellybee jelly bean dispenser (Seeed XIAO ESP32-C6). It joins your Wi-Fi, serves a page at
http://jellybee.local, and drops an exact number of beans on command from the page, a REST API or MCP (so an AI can
hand out rewards). The beam in the chute counts what actually falls. Each dispense can ping a webhook (Beeminder or
anything else), plays a chime, and the lights show what it is doing. No schedule runs anything here; no secrets in
the tree. Design notes: `Loose/notes/jelly-bean-dispenser.md`; wiring: `Loose/notes/jellybee-wiring.md`.

## Build and flash

```
arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32C6 --build-path /tmp/jb-prod jellybee
arduino-cli upload  --fqbn esp32:esp32:XIAO_ESP32C6 --build-path /tmp/jb-prod -p /dev/cu.usbmodemXXXX jellybee
arduino-cli monitor -p /dev/cu.usbmodemXXXX -c baudrate=115200
```

- Needs the `esp32:esp32` core 3.x and the `TMCStepper` library (0.7.3). Nothing else: JSON, HTTP, TLS, I2S and
  RMT come from the core.
- **Flash over USB only with the main USB-C power unplugged and the J jumper off.** The XIAO's USB and the main
  power are never connected at the same time. Unplug the XIAO USB before restoring J and main power.
- `partitions.csv` (used automatically) gives two 1.875 MB app slots instead of the default 1.25 MB. The first USB
  flash writes that table; settings live in NVS at the same address, so they are kept. The build is ~1.30 MB, just
  under the board's default 1.25 MB (1,310,720 byte) size check. If a later version grows past it, add
  `--build-property upload.maximum_size=1966080` to the compile command (the slot really is that big).
- After the first USB flash, updates go over Wi-Fi: Settings → Firmware → choose `/tmp/jb-prod/jellybee.ino.bin`,
  or `curl -H "Authorization: Bearer $KEY" -F firmware=@/tmp/jb-prod/jellybee.ino.bin http://jellybee.local/update`.

## Empty bench test and direct control

Compile from this folder with `arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32C6 --build-property upload.maximum_size=1966080 --build-property compiler.cpp.extra_flags=-DJB_BENCH --build-path /tmp/jb-bench-web .` and use that build path for USB upload.
Only the bench build enables the authenticated one-pocket jog. Secure the empty mechanism and keep clear. Debug shows the sensing status, beam and driver. Play the chime and check the idle chase. Confirm a single 45° jog. This plain move bypasses counting and jam recovery. Install the normal build before filling.

Join Jellybee-Setup and open http://192.168.4.1/app in a regular browser to use it without changing the saved network. Tap Get key then Authorize on each new browser or address. The setup network is open. Use it in trusted surroundings. Without internet, clock sync and online webhooks may be unavailable. The blue setup chase runs for three seconds every fifteen seconds when idle and healthy.

## First-time setup (for Danny and Bethany)

1. Plug the USB-C charger (it must support 9 V USB PD) into Jellybee. Keep the chute clear while
   it starts: it learns what "no bean" looks like.
2. The lights circle blue: it is waiting for Wi-Fi. On your phone, join the open network **Jellybee-Setup**; the setup
   page opens (if it doesn't, browse to http://192.168.4.1). Pick your 2.4 GHz home network, enter the password,
   tap Join. Jellybee restarts and joins it.
3. Back on your home Wi-Fi, open **http://jellybee.local**. Tap **Get key → Authorize**. Repeat on any new phone. Settings → Key → Show key reveals the API key.
4. Settings: daily cap, most beans per go, volume/mute (and "Play the chime"), lights, the webhook, time zone.

If the saved network is down for a minute at power-up, Jellybee opens Jellybee-Setup again (and keeps retrying the
old network every 3 minutes while no phone is connected to the access point). "Forget Wi-Fi" in Settings starts over.

**Trusted networks only.** Anyone who can reach Jellybee can retrieve the shared key and control dispensing, settings and firmware updates. This is an accidental-use guard. Each browser retrieves the key from the device page, then validates and saves it on Authorize. Reauthorize after rotation. Wi-Fi onboarding remains available before authorization on the setup network. Keep Jellybee off public networks and do not forward its port.

Settings → Reset bean counts clears today, lifetime and local history after confirmation while idle. Wi-Fi, API key, preferences and external webhook records stay unchanged. Forget Wi-Fi is separate.

Settings → Factory reset requires typing RESET. While idle, Jellybee clears its own Preferences namespace and restarts in Jellybee-Setup. The installed firmware stays. Wi-Fi, preferences, webhook credentials, counters and local history are lost. A fresh key is generated at startup. External records remain unchanged. Like other controls, this is available to anyone who authorizes on the local network.

## REST API

Full reference in Settings → Key → API reference, or http://jellybee.local/api/docs (page_api.h).

All need `Authorization: Bearer $KEY`; bodies are JSON, at most 4 KB.

```
KEY=yourkey; J=http://jellybee.local
# start a dispense: 202 + id at once; status/history show the outcome
curl -X POST $J/api/dispense -H "Authorization: Bearer $KEY" -d '{"count":3,"reason":"finished the run","source":"my script"}'
# block until done (up to 60 s): 200 + result
curl -X POST $J/api/dispense -H "Authorization: Bearer $KEY" -d '{"count":1,"wait":true}'
# a randomized reward: dispenses with probability 1/3, otherwise records a 0-bean "miss"
curl -X POST $J/api/dispense -H "Authorization: Bearer $KEY" -d '{"count":1,"chance":0.333,"wait":true}'
curl -H "Authorization: Bearer $KEY" $J/api/status
curl -H "Authorization: Bearer $KEY" "$J/api/history?limit=10"
curl -X POST -H "Authorization: Bearer $KEY" $J/api/stop
```

Dispense result `status`: `ok`, `miss` (the chance roll), `jammed` (anti-jam ladder exhausted, needs a hand),
`empty` (no further drops after recovery), `timeout` (travel budget used up, delivery uncertain), `stopped`, `driver_error`,
`beam_blocked`, `low_power` (under 8.5 V), or `running`. `beans` is what the beam counted. Refusals: 400 bad input or
over the per-call max, 409 busy (one at a time), 429 over the daily cap, 503 low power. Other endpoints:
`GET/POST /api/settings` (partial updates), `POST /api/token` (new key), `POST /api/sound/preview`,
`POST /api/wifi {"ssid","password"}`, `POST /api/wifi/reset`, `GET /api/scan`, `POST /update` (multipart .bin).

History (last 50) is RAM only; today's count, its date and the all-time total persist.

## MCP

Streamable HTTP at `POST /mcp`, JSON responses (no SSE), protocol 2025-06-18. Tools: `help()` (field guide), `dispense(count, reason,
chance?)` (waits for the result), `status()`, `history(limit?)`. Same Bearer key.

```
claude mcp add --transport http jellybee http://jellybee.local/mcp --header "Authorization: Bearer $KEY"
curl -X POST $J/mcp -H "Authorization: Bearer $KEY" -H "Content-Type: application/json" \
  -d '{"jsonrpc":"2.0","id":1,"method":"tools/call","params":{"name":"dispense","arguments":{"count":2,"reason":"tests pass"}}}'
```

## Webhook

One URL. `https://www.beeminder.com/<user>/<goal>` posts a Beeminder datapoint (auth_token = the token field, value
1 per dispense or the bean count, comment "🐝 3 beans · source · reason", requestid = dispense id). Any other URL
gets `{"id","beans","value","source","reason","time"}` with `Authorization: Bearer <token>` if set. Three tries
(now, +5 s, +30 s), RAM only, sent for `ok`, `miss` and anything that dropped beans. HTTPS is verified against the
root CAs in `root_cas.h` (Let's Encrypt, Amazon, Google, DigiCert, Sectigo); add a root there for other services.

## Lights and sound

Home includes a light guide. rc11 trips below a 15-sample rolling mean of 64. Debug and history show recovery attempts, valid sample count and lowest full-window average.

Idle: honey rim breathing, a bee chasing round the figure eight. Dispensing: faster chase, white flash per bean.
Jam: red pulse. Empty: amber blink. Under 8.5 V ("needs a USB-C charger"): rim dark, figure eight slowly fills ember
red. Wi-Fi setup: blue dot circling the rim. Error patterns clear on the next dispense or after 30 minutes. Total LED
current is capped at 1.5 A. The chime is the proven 523/659/784 Hz one, precomputed at boot; volume 50 = the bench
6400 peak, 100 = 12800. A missed roll plays a soft two-note "oh well". Mute keeps the volume.

## Serial console (115200, service only)

`status`, `d N` (bypasses the caps, no webhook), `p` (one pocket), `r` (one turn), `stop` (any line also stops a
move), `beam` (5 s), `cfg`, `token`. With USB plugged in, main power is off, so motor commands report the driver not
answering unless the bench supply is on VM.

## What's in config.h

Pins; motor constants from bench v0.12 (1600 steps/rev, 8 pockets, 60 deg/s, 1000 mA, 300 ms enable settle, park 40
steps, 6 dry pockets, budget count+3 pockets, ladder 3 levels / 6 trips, StallGuard mean 60 over 15 readings,
MIN_BEAN_US 1000); voltage divider and the 8.5 V limit; the LED chain (`LED_TOTAL`, `RIM_START`, `RIM_COUNT`,
`FIG8_START`, `FIG8_COUNT`, `FIG8_CENTER` zero-based crossing offset for the 16-step chase, current cap); audio rate and peak; Wi-Fi
timeouts; history length; defaults (daily cap 30, per call 10, volume 50, brightness 40, time zone US Pacific with daylight saving, both LED colors honey #ff8c0a).

## Files

`jellybee.ino` setup and loop · `config.h` constants · `motor.*` stepper, driver and dispense (bench port) ·
`beam.*` bean counting · `dispense.*` jobs, history, caps · `leds.*` · `sound.*` · `power.*` voltage sense ·
`net.*` Wi-Fi, setup AP, captive DNS, mDNS, NTP · `web.*` server, auth, settings, OTA · `api.*` REST ·
`mcp.*` · `webhook.*` · `settings.*` flash storage · `json.*` small JSON reader/writer · `console.*` ·
`page_main.h`, `page_setup.h` the pages · `root_cas.h` · `partitions.csv`.

Why no ArduinoJson, HTTPClient, DNSServer, ESP_I2S or the Arduino RMT wrapper: together they pushed the build to
1.46 MB, over the 1.25 MB slot. The replacements are small and commented.

rc9 starts the 100 ms StallGuard timer after enabling the motor for each watched segment. Invalid samples still stop motion and now report the value and net microsteps. Debug → Turn one pocket requires JB_BENCH and an empty hopper.

rc10 Settings stores infinity_color and glow_color independently as 24-bit RGB integers for idle and dispensing. Setup, alerts and bean sparkles retain their original colors. Existing saved time zones survive upgrades.

rc12 Debug offers one confirmed recovery stage at a time via POST /api/dejam. Stop remains available. Manual recovery logs detected beans without a webhook. Completion cannot establish wheel motion.

rc13 starts each actual dispense with up to 36 reverse microsteps (8.1 degrees), then holds for 100 ms. Beam detections during both phases count. No forward or parking move if already satisfied. Manual de-jam and chance misses are unchanged.

rc14 uses four consecutive pocket pitches without a detection as a second recovery trigger. Each such attempt adds four pitches to the travel budget. Three recovery stages maximum per request shared with load triggers. Recovery drops count and can end the request. A truly empty hopper can also run all three stages.

rc15 (2026-12-22, after the bean load was doubled): request 2db4c9-17 used all three recovery stages and still stuck at 1 of 3. The first recovery now raises the motor from 1000 to 1300 mA RMS (MOTOR_BOOST_MA) until the request ends; the next request starts at 1000 again. Two stages were added: 4 = back 90 degrees without returning, 5 = wide shimmy. Load trips and min_load_mean use only normal-current readings, because the threshold was tuned at 1000 mA. Missed drops remain the trigger while boosted. If a load trip occurred, giving up reports jammed. Otherwise it still reports empty (amber), worded "Stuck or out of beans". Manual de-jam also uses the higher current.

rc16 (2026-12-22): Christopher found the rc15 jam was too much bean weight. The motor now always runs at 1300 mA RMS, replacing the rc15 boost. The load trip is off (SG_TRIP_ON) because its threshold was tuned at 1000 mA and it missed real jams; readings are still reported. Four pockets without a drop trigger the same five recovery stages. Use a maximum fill level: more current does not fix an overfilled tube.

rc17 (2026-12-22): Christopher saw only a tiny wiggle and got 0 of 10 on rc16. Moves are larger: 30 degrees back before every dispense (was 8), recovery 1 = back 45 (was 20), 2 = three 30-degree shimmies (was 5), 5 = four cycles of back 60, forward 40 (was 30 and 20). Commanded angle is not wheel angle: if the 90-degree stages look like a small wiggle, the motor is stalling or its coupling is slipping.
