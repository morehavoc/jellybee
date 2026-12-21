// Webhook, per "Webhook, simplified" in the design notes. One URL setting decides the format:
//  - https://www.beeminder.com/<user>/<goal>  -> Beeminder datapoint (auth_token, value, comment, requestid = dispense id,
//    so a retry can never count twice)
//  - anything else -> JSON POST {id, beans, value, source, reason, time}, with "Authorization: Bearer <token>" if set.
// value is 1 per trigger, or the bean count if that setting is on. Delivery: 3 tries with backoff, held in RAM only,
// on its own task so it never delays a dispense. HTTPS certificates are verified against the roots in root_cas.h.
// The request is written by hand (HTTPClient costs flash the OTA slot does not have).
#include "webhook.h"
#include "settings.h"
#include "config.h"
#include "root_cas.h"
#include "util.h"
#include <WiFi.h>
#include <NetworkClientSecure.h>
#include "json.h"

static QueueHandle_t queue;
static String lastResult = "none yet";

static String urlEncode(const String &s) {
  String o;
  for (uint8_t c : s) {
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') o += (char)c;
    else { char b[4]; snprintf(b, sizeof b, "%%%02X", c); o += b; }
  }
  return o;
}

// "https://www.beeminder.com/alice/beans" -> "alice", "beans". Anything else is a plain webhook.
static bool beeminderGoal(const String &url, String &user, String &goal) {
  String u = url;
  if (u.endsWith("/")) u.remove(u.length() - 1);
  for (const char *p : {"https://www.beeminder.com/", "https://beeminder.com/"}) {
    if (!u.startsWith(p)) continue;
    String rest = u.substring(strlen(p));
    int slash = rest.indexOf('/');
    if (slash <= 0 || rest.indexOf('/', slash + 1) >= 0) return false;
    user = rest.substring(0, slash); goal = rest.substring(slash + 1);
    return user != "api" && goal.length() > 0;
  }
  return false;
}

// One HTTP/1.1 POST on a connected client. Returns the status code, or -2 if there was no reply.
template <typename C> static int postOn(C &c, const String &host, const String &path, const char *type,
                                        const String &bearer, const String &body) {
  c.printf("POST %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: Jellybee/%s\r\nContent-Type: %s\r\nContent-Length: %u\r\nConnection: close\r\n",
           path.c_str(), host.c_str(), JB_VERSION, type, (unsigned)body.length());
  if (bearer.length()) c.printf("Authorization: Bearer %s\r\n", bearer.c_str());
  c.print("\r\n");
  c.print(body);
  c.setTimeout(10000);
  String status = c.readStringUntil('\n');             // "HTTP/1.1 200 OK"
  c.stop();
  int sp = status.indexOf(' ');
  return sp > 0 ? status.substring(sp + 1).toInt() : -2;
}

// Returns the HTTP status, -1 if it could not connect (or the certificate did not verify), -2 if no reply.
static int post(const String &url, const char *type, const String &bearer, const String &body) {
  bool https = url.startsWith("https://");
  String rest = url.substring(https ? 8 : 7);
  int slash = rest.indexOf('/');
  String host = slash < 0 ? rest : rest.substring(0, slash), path = slash < 0 ? "/" : rest.substring(slash);
  int port = https ? 443 : 80, colon = host.indexOf(':');
  if (colon >= 0) { port = host.substring(colon + 1).toInt(); host = host.substring(0, colon); }
  if (https) {
    NetworkClientSecure c;
    c.setCACert(WEBHOOK_ROOT_CAS);
    c.setHandshakeTimeout(15);
    if (!c.connect(host.c_str(), port, 10000)) return -1;
    return postOn(c, host, path, type, bearer, body);
  }
  NetworkClient c;
  if (!c.connect(host.c_str(), port, 10000)) return -1;
  return postOn(c, host, path, type, bearer, body);
}

static int send(const HistoryEntry &e, const String &url, const String &token, bool beanValue) {
  int value = beanValue ? e.beans : 1;
  String user, goal, body;
  if (beeminderGoal(url, user, goal)) {
    String comment = String("\xF0\x9F\x90\x9D ") + e.beans + (e.beans == 1 ? " bean" : " beans") + " \xC2\xB7 " + e.source;
    if (e.reason[0]) comment += String(" \xC2\xB7 ") + e.reason;
    body = "auth_token=" + urlEncode(token) + "&value=" + value + "&comment=" + urlEncode(comment) + "&requestid=" + urlEncode(e.id);
    if (e.epoch) body += "&timestamp=" + String(e.epoch);
    return post("https://www.beeminder.com/api/v1/users/" + user + "/goals/" + goal + "/datapoints.json",
                "application/x-www-form-urlencoded", "", body);
  }
  JsonOut o;
  o.obj().str("id", e.id).num("beans", (long)e.beans).num("value", (long)value).str("source", e.source).str("reason", e.reason);
  if (e.epoch) { char t[80]; time_t s = e.epoch; struct tm tm; gmtime_r(&s, &tm); snprintf(t, sizeof t, "%04d-%02d-%02dT%02d:%02d:%02dZ", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec); o.str("time", t); }
  else o.null("time");
  return post(url, "application/json", token, o.end().text());
}

static void webhookTask(void *) {
  HistoryEntry e;
  for (;;) {
    if (xQueueReceive(queue, &e, portMAX_DELAY) != pdTRUE) continue;
    String url, token; bool beanValue;
    { StateLock l; url = settings.webhookUrl; token = settings.webhookToken; beanValue = settings.webhookBeanValue; }
    if (!url.length()) continue;
    static const uint32_t backoffMs[] = {0, 5000, 30000};
    int code = 0;
    for (int attempt = 0; attempt < 3; attempt++) {
      vTaskDelay(pdMS_TO_TICKS(backoffMs[attempt]));
      if (!WiFi.isConnected()) { code = -1; continue; }
      code = send(e, url, token, beanValue);
      if (code >= 200 && code < 300) break;
      if (code >= 400 && code < 500 && code != 408 && code != 429) break;   // our mistake (bad token, bad URL): retrying won't help
    }
    String r = String(e.id) + (code >= 200 && code < 300 ? ": sent (" : ": failed (") + (code > 0 ? String(code) : code == -1 ? String("could not connect") : String("no reply")) + ")";
    logf("webhook %s\n", r.c_str());
    StateLock l; lastResult = r;
  }
}

void webhookBegin() {
  queue = xQueueCreate(8, sizeof(HistoryEntry));
  xTaskCreate(webhookTask, "webhook", 8192, nullptr, 1, nullptr);
}

void webhookQueue(const HistoryEntry &e) { if (queue) xQueueSend(queue, &e, 0); }

String webhookLastResult() { StateLock l; return lastResult; }
