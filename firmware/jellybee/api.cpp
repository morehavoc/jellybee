#include "api.h"
#include "web.h"
#include "config.h"
#include "settings.h"
#include "power.h"
#include "beam.h"
#include "motor.h"
#include "net.h"
#include "webhook.h"
#include "util.h"
#include <WiFi.h>

// Local time with its UTC offset, e.g. 2026-12-24T09:15:00-0500 (by hand: strftime costs 3 KB of flash).
static String isoTime(time_t t) {
  struct tm l, u;
  localtime_r(&t, &l);
  gmtime_r(&t, &u);
  int off = (l.tm_hour - u.tm_hour) * 60 + (l.tm_min - u.tm_min);
  if (l.tm_yday != u.tm_yday) off += (l.tm_year != u.tm_year ? (l.tm_year < u.tm_year ? -1 : 1) : (l.tm_yday < u.tm_yday ? -1 : 1)) * 1440;
  char b[80];
  snprintf(b, sizeof b, "%04d-%02d-%02dT%02d:%02d:%02d%c%02d%02d", l.tm_year + 1900, l.tm_mon + 1, l.tm_mday, l.tm_hour,
           l.tm_min, l.tm_sec, off < 0 ? '-' : '+', abs(off) / 60, abs(off) % 60);
  return b;
}

static void entryFields(JsonOut &o, const HistoryEntry &e) {
  o.str("id", e.id);
  if (e.epoch) o.str("time", isoTime(e.epoch)); else o.null("time");
  o.num("uptime_s", (long)e.uptimeS)
   .num("requested", (long)e.requested)
   .num("beans", (long)e.beans)
   .str("status", e.status);
  if (e.motorRun) {
    o.num("no_drop_recoveries", (long)e.dryRecoveries).num("recovery_attempts", (long)e.recoveries).num("load_samples", (long)e.samples);
    if (e.minSum < 0) o.null("min_load_mean");
    else o.num("min_load_mean", (double)e.minSum / SG_WINDOW, 2);
  }
  if (e.chance >= 0) o.num("chance", e.chance, 3);
  o.str("source", e.source).str("reason", e.reason).str("message", e.detail);
}

String apiEntryJson(const HistoryEntry &e) {
  JsonOut o;
  o.obj(); entryFields(o, e); o.end();
  return o.text();
}

String apiHistoryJson(int limit) {
  static HistoryEntry tmp[HISTORY_LEN];      // static: 50 entries are ~13 KB, too big for a task stack
  int n = historyCopy(tmp, constrain(limit, 1, HISTORY_LEN));
  JsonOut o;
  o.arr();
  for (int i = 0; i < n; i++) { o.obj(); entryFields(o, tmp[i]); o.end(); }
  return o.end().text();
}

String apiStatusJson() {
  int cap, perCall; uint32_t today, total, day; String zone;
  {
    StateLock l;
    rollDayIfNeeded();
    day = counters.day; zone = settings.tz;
    cap = settings.dailyCap; perCall = settings.perCallMax; today = counters.today; total = counters.total;
  }
  JsonOut o;
  o.obj()
   .str("name", "Jellybee").str("version", JB_VERSION)
   .boolean("busy", dispenseBusy())
   .str("tz", zone).num("counter_day", (long)day)
   .num("today", (long)today).num("daily_cap", (long)cap).num("left_today", (long)max(0, cap - (int)today))
   .num("per_call_max", (long)perCall).num("total", (long)total);
  HistoryEntry last;
  if (historyLast(last)) o.raw("last", apiEntryJson(last)); else o.null("last");
#ifdef JB_BENCH
  o.boolean("bench", true).str("jog", jogReport());
#endif
  o.obj("power").boolean("sensed", HAS_VSENSE);
  if (HAS_VSENSE) o.num("volts", powerVolts(), 1).boolean("ok", !powerLow());
  else o.null("volts").null("ok");
  o.end();
  o.obj("wifi")
   .str("mode", netSetupMode() ? (netConnected() ? "station+setup" : "setup") : "station")
   .boolean("connected", netConnected());
  if (netConnected()) o.str("ssid", WiFi.SSID()).num("rssi", (long)WiFi.RSSI()).str("ip", WiFi.localIP().toString());
  o.end();
  time_t now = time(nullptr);
  if (now > 1700000000) o.str("time", isoTime(now)); else o.null("time");
  o.num("uptime_s", (long)(millis() / 1000))
   .str("beam", digitalRead(PIN_BEAM) == beamIdleLevel() ? "clear" : "blocked")
   .str("driver", motorDriverOk() ? "ok" : "not answering (or not used yet)")
   .str("webhook", webhookLastResult())
   .num("free_heap", (long)ESP.getFreeHeap())
   .end();
  return o.text();
}

DispenseOutcome apiDispense(const JsonIn &j, const char *prefix, const String &source, bool wait) {
  DispenseOutcome out;
  auto path = [&](const char *k) { static String p; p = String(prefix) + k; return p.c_str(); };
  auto refuse = [&](int code, const String &msg) {
    out.http = code; out.error = msg;
    JsonOut o; o.obj().str("error", msg).end(); out.json = o.text();
    return out;
  };
  DispenseRequest req;
  long count;
  if (!j.getInt(path("count"), count)) return refuse(400, "count (a whole number of beans) is required.");
  req.count = constrain(count, -1L, 1000L);              // dispenseStart gives the real limits in its message
  if (j.type(path("chance")) != JsonIn::NONE && j.type(path("chance")) != JsonIn::NUL) {
    double c;
    if (!j.getNum(path("chance"), c) || !(c >= 0 && c <= 1)) return refuse(400, "chance must be a number from 0 to 1.");
    req.chance = c;
  }
  j.getStr(path("reason"), req.reason);
  req.source = source;
  req.reason = req.reason.substring(0, sizeof(HistoryEntry::reason) - 1);   // clamp rather than refuse
  req.source = req.source.substring(0, sizeof(HistoryEntry::source) - 1);

  StartResult r = dispenseStart(req);
  if (r.error.length()) {
    out.http = r.http; out.error = r.error;
    JsonOut o; o.obj().str("error", r.error);
    if (r.entry.id[0]) o.raw("result", apiEntryJson(r.entry));
    out.json = o.end().text();
    return out;
  }
  out.entry = r.entry;
  out.http = r.http;
  if (out.http == 202 && wait && dispenseWait(out.entry.id, WAIT_MAX_MS, out.entry)) out.http = 200;
  out.json = apiEntryJson(out.entry);
  return out;
}

void apiRegister() {
  webOnBody("/api/dispense", HTTP_POST, [] {
    if (!webCheckAuth()) return;
    const String &b = webBody();
    JsonIn j(b);
    if (b.length() && !(j.valid() && j.type() == JsonIn::OBJECT)) return webSendError(400, "Body must be a JSON object.");
    String source = "api";
    bool wait = false;
    j.getStr("source", source);
    j.getBool("wait", wait);
    DispenseOutcome d = apiDispense(j, "", source, wait);
    webSendJson(d.http, d.json);
  });
  server.on("/api/status", HTTP_GET, [] { if (webCheckAuth()) webSendJson(200, apiStatusJson()); });
  server.on("/api/history", HTTP_GET, [] {
    if (!webCheckAuth()) return;
    int limit = server.hasArg("limit") ? server.arg("limit").toInt() : HISTORY_LEN;
    webSendJson(200, "{\"history\":" + apiHistoryJson(limit) + "}");
  });
  webOnBody("/api/stop", HTTP_POST, [] {
    if (!webCheckAuth()) return;
    dispenseStop();
    webSendJson(200, "{\"ok\":true}");
  });
}
