#pragma once
#include <pgmspace.h>
static const char PAGE_API[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Jellybee • API reference</title>
<style>
body{margin:auto;max-width:760px;padding:24px 5% 60px;background:#fff9ed;color:#352213;font:16px/1.5 system-ui;overflow-wrap:anywhere}
h1,h2,h3{line-height:1.2}h1{font-size:2.2em;margin:12px 0}h2{margin:1.6em 0 .6em;border-top:3px solid #ffb72b;padding-top:14px}
a{color:#006659;font-weight:650}nav{display:flex;flex-wrap:wrap;gap:8px 18px}
code,pre{font: .91em/1.5 ui-monospace,monospace}code{background:#ffe7af;padding:2px 4px;border-radius:4px}
pre{background:#30241c;color:#fff1ce;border-radius:12px;padding:14px;overflow:auto}dt{font-weight:bold;margin-top:14px}dd{margin:4px 0}small{font-weight:bold;letter-spacing:.1em}
@media print{body{font-size:11pt;background:white;padding:0}pre{white-space:pre-wrap;color:black;border:1px solid #aaa;background:white}nav{display:none}h2,h3,dt{break-after:avoid}pre,dd{break-inside:avoid}}
</style>
<small>JELLYBEE / DEVELOPER GUIDE</small>
<h1>API reference</h1>
<nav><a href="#start">Start</a><a href="#beans">Dispense</a><a href="#read">Read results</a><a href="#hooks">Webhooks</a><a href="#settings">Settings</a><a href="#mcp">MCP</a><a href="#admin">Device</a></nav>
<p>For rc9 through rc14. Color settings and the onboard <code>/api/docs</code> page arrive in rc10. Examples use a Mac or Linux terminal on the same network.</p>
<h2 id="start">01 / Connect</h2>
<p>Open <a href="http://jellybee.local/app">Jellybee</a> → Get key → Authorize. Already connected? Settings → Key → Show key. Use the device IP if the name fails. Anyone who can reach the page can retrieve the key. Keep it on a trusted LAN. HTTP is unencrypted.</p>
<p>Run these lines together. Paste the key at the prompt. The first request just reads status.</p>
<pre>J=http://jellybee.local
printf 'Jellybee key: '
read -rs KEY
echo
jb() {
  curl -sS -H "Authorization: Bearer $KEY" \
    -H 'Content-Type: application/json' "$J$1" "${@:2}"
}
jb /api/status</pre>
<p>Keep using this shell. Send JSON objects up to 4096 bytes. The examples use <code>-d</code> for POST. Only firmware upload uses multipart.</p>
<h2 id="beans">02 / Dispense</h2>
<h3>POST /api/dispense</h3>
<p>From rc14 Jellybee also triggers recovery after four consecutive pocket pitches without a drop. All triggers share five attempts per request (45° reverse, 30° shimmy, 90° reverse and return, 90° reverse, wide shimmy). From rc16 load readings are reported but no longer trigger recovery. <code>no_drop_recoveries</code> counts the subset triggered by missing drops. A genuinely empty hopper can also trigger these moves.</p>
<p>From rc13 each motor dispense starts with a short reverse (about 30° from rc17) and a 100 ms pause. Any beans detected count toward the target. This preventive move is excluded from recovery_attempts.</p>
<p><b>No motor test.</b> This records a miss and sends a real webhook if enabled. It can log a datapoint. The daily cap and normal checks still apply.</p>
<pre>jb /api/dispense -d '{"count":1,"chance":0,"reason":"test"}'</pre>
<p><b>Real beans.</b> This requests two and waits for the result.</p>
<pre>jb /api/dispense -d '{"count":2,"wait":true,"source":"script","reason":"tests passed"}'</pre>
<dl>
<dt>count · required integer</dt><dd>1 through per_call_max, within left_today. The whole request must fit before the roll.</dd>
<dt>chance · number 0–1</dt><dd>One roll for the entire request. Omit or use 1 for certain dispensing. A miss counts zero beans.</dd>
<dt>wait · boolean, default false</dt><dd>False returns 202 with an ID while running. True holds the web server for up to 60 seconds, then returns 200 if finished or 202 if still running. For responsive Stop controls use false. A miss returns 200 immediately.</dd>
<dt>source · string, default api</dt><dd>Caller label, truncated to 31 bytes.</dd>
<dt>reason · optional string</dt><dd>Truncated to 95 bytes. Both labels appear in history and outgoing webhooks.</dd>
</dl>
<h3>POST /api/stop</h3>
<pre>jb /api/stop -d '{}'</pre>
<p>Requests a stop and returns <code>{"ok":true}</code>. Check the final bean count in history.</p>
<h2 id="read">03 / Read results</h2>
<pre>jb /api/status
jb '/api/history?limit=5'</pre>
<h3>GET /api/history?limit=50</h3>
<p>Returns <code>{"history":[...]}</code>, newest first. Limit 1–50, default 50. History clears on restart. Counters persist. Example entry, also the shape returned by dispense and status.last</p>
<pre>{
  "id":"abc123-4", "time":"2026-12-21T11:20:30-0800",
  "uptime_s":125, "requested":2, "beans":2,
  "status":"ok", "source":"script",
  "reason":"tests passed", "message":"2 beans."
}</pre>
<p>After a motor run rc11 reports <code>recovery_attempts</code> (unjam routines started), <code>load_samples</code> (valid readings) and <code>min_load_mean</code> (lowest 15-reading average, null without a full window). From rc16 this is informational only. The wheel has no position feedback. A stuck wheel can also produce empty or timeout.</p>
<p>Optional <code>chance</code> appears for a roll. Time is local with UTC offset or null before clock sync. Match the ID in history after a 202 or lost reply. <b>Never automatically repeat a dispense.</b> A retry can drop more beans.</p>
<dl>
<dt>running · ok · miss</dt><dd>In progress, target reached, or chance roll missed. Use beans for the actual count, even on failure.</dd>
<dt>empty · timeout · stopped</dt><dd>No further drops after recovery, travel limit reached, or stop requested. Check hopper and sensor.</dd>
<dt>jammed · beam_blocked · driver_error · low_power</dt><dd>Recovery exhausted, chute blocked, driver or load reading fault, or low sensed voltage. Check message before retrying.</dd>
</dl>
<h3>GET /api/status</h3>
<p><b>Device</b> — name, version, busy, time, uptime_s, free_heap (bytes), beam, driver, webhook (latest delivery report). bench=true adds the Debug jog on real hardware. Dispense limits still apply. jog shows the latest service turn, commanded pulses, driver enable, microstep counter and raw driver status. Gift builds omit these fields.</p>
<p><b>Counts</b> — rc10 adds tz (POSIX zone) and counter_day (local YYYYMMDD, 0 unknown). A full request must fit before starting. Only sensor detections count at completion, even for partial deliveries. Zero-bean timeouts use zero. A date change clears today on the next check. Without a synced clock the saved count remains. Fields include today, daily_cap, left_today, per_call_max, total, last (entry or null).</p>
<p><b>Network</b> — wifi.mode (station, setup or station+setup), connected, and when connected ssid, rssi and ip. <b>Power</b> — power.sensed, volts and ok. On this unit sensed is false and the other two are null.</p>
<h3>Light guide</h3><p>Slow chase means idle, fast chase means dispensing and a warm flash means a bean was detected. Blue chase indicates Wi-Fi setup. Amber blinking means no further drops after recovery. Red pulsing means jam recovery gave up. Unplug before clearing the wheel or chute. Warnings clear after 30 minutes or when dispensing starts again.</p>
<h3>Errors</h3>
<p>Check HTTP status and <code>{"error":"..."}</code>. Some failures include a result entry. A completed HTTP 200 can still report a mechanical fault.</p>
<p>400 invalid input or per-call limit · 401 key missing or wrong · 403 key recovery origin · 404 unknown route · 409 busy or unavailable · 413 body too large · 429 daily cap · 500 reset or update failed · 503 low sensed voltage.</p>
<h2 id="hooks">04 / Receive a webhook</h2>
<p>Settings → Webhook → enter one HTTP or HTTPS URL. Clear the URL to disable. Use a separate optional token. Jellybee sends a JSON POST with <code>Authorization: Bearer &lt;webhook token&gt;</code> only if configured.</p>
<pre>{
  "id":"abc123-4", "beans":2, "value":1,
  "source":"script", "reason":"tests passed",
  "time":"2026-12-21T19:20:30Z"
}</pre>
<p>Time is UTC or null. <b>trigger</b> sends value 1 even for a miss. <b>beans</b> sends the actual count. Events cover ok, miss and any partial result with beans. No event for a zero-bean empty run, refusal or service jog. For the full status match id in history.</p>
<p>Return 2xx promptly. Deduplicate by id. Up to three tries, immediately, then after 5 and 30 seconds respectively. Most 4xx stop retries except 408 and 429. The queue is in memory. Check status.webhook for delivery.</p>
<p><b>Beeminder</b> — enter <code>https://www.beeminder.com/USER/GOAL</code> and the Beeminder token. Jellybee submits a form datapoint with auth_token, value, comment, requestid and timestamp when known.</p>
<h2 id="settings">05 / Settings</h2>
<h3>GET /api/settings · POST /api/settings</h3>
<p>GET reads settings. POST sends only changed fields and returns the updated settings. Example changes brightness.</p>
<pre>jb /api/settings
jb /api/settings -d '{"brightness":40}'</pre>
<dl>
<dt>daily_cap · per_call_max</dt><dd>Integers 1–500 and 1–40, defaults 30 and 10. Numeric limits clamp to range.</dd>
<dt>volume · brightness · muted · leds_on</dt><dd>Integers 0–100 (defaults 50 and 40), then two booleans.</dd>
<dt>infinity_color · glow_color (rc10+)</dt><dd>RGB integers 0–16777215. Convert hex to decimal, e.g. blue #0000ff is 255. Both default to honey #ff8c0a.</dd>
<dt>tz</dt><dd>POSIX time zone, 1–64 bytes. Pacific is PST8PDT,M3.2.0,M11.1.0. rc9 defaults to Eastern, rc10 to Pacific. Updates preserve a saved zone.</dd>
<dt>webhook_url · webhook_token · webhook_value</dt><dd>URL and token up to 200 bytes each. Empty string clears each separately. Token is write-only. Value is trigger (default) or beans.</dd>
<dt>Read only</dt><dd>per_call_hard_limit, webhook_token_set, wifi_ssid, version.</dd>
</dl>
<h2 id="mcp">06 / Claude Code and MCP</h2>
<p>After setting KEY and J above, register the local server. The client stores the key. Update the registration if the key changes.</p>
<pre>claude mcp add --transport http jellybee "$J/mcp" \
  --header "Authorization: Bearer $KEY"</pre>
<p>Try “Check Jellybee status without dispensing.” Tools are <code>help()</code> (field guide, rc10+), <code>status()</code>, <code>history(limit?)</code> (default 10, max 50) and <code>dispense(count, reason?, chance?)</code>. Dispense waits up to 60 seconds and moves real hardware.</p>
<h3>POST /mcp</h3>
<pre>jb /mcp -d '{"jsonrpc":"2.0","id":1,"method":"tools/list"}'
jb /mcp -d '{"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"status","arguments":{}}}'</pre>
<p>JSON-RPC 2.0, protocol 2025-06-18, one object per request. Supports initialize, ping, tools/list and tools/call. Notifications return 202. Check error or result.isError and result.structuredContent. No sessions or SSE. GET and DELETE return 405.</p>
<h2 id="admin">07 / Device and maintenance</h2>
<p>Bearer key required unless stated. Empty POST actions accept <code>{}</code>. Successful actions normally return ok and an optional message.</p>
<dl>
<dt>GET / · /app · /wifi · /api/docs</dt><dd>Public pages for automatic landing, controls, setup and this guide (rc10+).</dd>
<dt>POST /api/claim</dt><dd>Get key uses the device page’s matching HTTP Origin and X-Jellybee-Key header set to get. Returns token without prior authorization.</dd>
<dt>POST /api/token</dt><dd>Rotates the key immediately and returns token. All old clients must reconnect.</dd>
<dt>POST /api/sound/preview</dt><dd>Play the preview chime.</dd>
<dt>GET /api/scan?rescan=1</dt><dd>Array of ssid, rssi, open objects. Omit rescan for cached results. Rescan starts a new scan after returning available results. Read again later. No key in setup mode.</dd>
<dt>POST /api/wifi</dt><dd>Send ssid (1–32 bytes) and password (8–63 bytes or empty for open). Saves and reboots. No key in setup mode.</dd>
<dt>POST /api/wifi/reset</dt><dd>Forgets Wi-Fi and restarts in Jellybee-Setup. Keeps settings and counts.</dd>
<dt>POST /api/counts/reset</dt><dd>Body <code>{"confirm":"reset counts"}</code> erases daily and lifetime counts and history.</dd>
<dt>POST /api/factory/reset</dt><dd>Exact body <code>{"confirm":"RESET"}</code> with no extra whitespace. Erases settings, Wi-Fi, key and counts. Keeps firmware and restarts in setup.</dd>
<dt>POST /update</dt><dd>Multipart form file field firmware, application .bin only. Use Settings while idle. Successful upload restarts the device.</dd>
<dt>POST /api/dejam · rc12+</dt><dd>Debug sends <code>{"level":1,"confirm":"DEJAM"}</code>. One move only. 1 reverses 45°, 2 shimmies three times, 3 reverses 90° and returns. Keep clear. Stop via /api/stop. Check history. recovery_done means the sequence ended, not proof of movement. Sensor detections count, no webhook.</dd>
<dt>POST /api/jog · bench only</dt><dd>Queues one pocket without counting. Empty hopper only. Keep clear. Absent on gift firmware.</dd>
</dl>
<a href="#start">Back to start ↑</a>
</html>)HTML";
