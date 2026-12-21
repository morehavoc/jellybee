// Web server: pages, auth, settings, Wi-Fi setup and OTA. The dispense/status/history API is in api.cpp, MCP in mcp.cpp.
#include "web.h"
#include "api.h"
#include "mcp.h"
#include "config.h"
#include "settings.h"
#include "net.h"
#include "sound.h"
#include "power.h"
#include "dispense.h"
#include "util.h"
#include "page_main.h"
#include "page_api.h"
#include "page_setup.h"
#include <WiFi.h>
#include <Update.h>

WebServer server(80);

// ---------------------------------------------------------------- body collection and helpers
static String body;
static bool bodyTooBig = false;

const String &webBody() { return body; }

// WebServer would otherwise malloc whatever Content-Length a client claims; this keeps at most MAX_BODY bytes.
class BodyRoute : public RequestHandler {
 public:
  BodyRoute(const char *uri, HTTPMethod m, std::function<void()> fn) : uri_(uri), method_(m), fn_(fn) {}
  bool canHandle(WebServer &, HTTPMethod m, const String &uri) override { return m == method_ && uri == uri_; }
  bool canRaw(WebServer &, const String &uri) override { return uri == uri_; }
  void raw(WebServer &, const String &, HTTPRaw &r) override {
    if (r.status == RAW_START) { body = ""; bodyTooBig = false; }
    else if (r.status == RAW_WRITE && !bodyTooBig) {
      if (body.length() + r.currentSize > MAX_BODY) { bodyTooBig = true; body = ""; }
      else body.concat((const char *)r.buf, r.currentSize);
    }
  }
  bool handle(WebServer &s, HTTPMethod m, const String &uri) override {
    if (!canHandle(s, m, uri)) return false;
    if (bodyTooBig) { webSendError(413, "Request body over " + String(MAX_BODY) + " bytes."); bodyTooBig = false; }
    else fn_();
    body = "";
    return true;
  }
 private:
  String uri_; HTTPMethod method_; std::function<void()> fn_;
};

void webOnBody(const char *uri, HTTPMethod method, std::function<void()> fn) {
  server.addHandler(new BodyRoute(uri, method, fn));
}

void webSendJson(int code, const String &json) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", json);
}

void webSendError(int code, const String &msg) {
  JsonOut o;
  o.obj().str("error", msg).end();
  webSendJson(code, o.text());
}

static bool tokenMatches(const String &header) {
  if (!header.startsWith("Bearer ")) return false;
  String given = header.substring(7);
  given.trim();
  StateLock l;
  return safeEquals(given, settings.token);
}

bool webCheckAuth() {
  if (tokenMatches(server.header("Authorization"))) return true;
  server.sendHeader("WWW-Authenticate", "Bearer realm=\"jellybee\"");
  webSendError(401, "Missing or wrong key. Send it as: Authorization: Bearer <key>.");
  return false;
}

// An empty body counts as {}. Anything else must be a JSON object.
static bool bodyIsObject(const JsonIn &j) {
  if (!body.length() || (j.valid() && j.type() == JsonIn::OBJECT)) return true;
  webSendError(400, "Body must be a JSON object.");
  return false;
}

static void sendOk(const String &message) {
  JsonOut o;
  o.obj().boolean("ok", true);
  if (message.length()) o.str("message", message);
  webSendJson(200, o.end().text());
}

// ---------------------------------------------------------------- settings
static String settingsJson() {
  StateLock l;
  JsonOut o;
  o.obj()
   .num("daily_cap", (long)settings.dailyCap)
   .num("per_call_max", (long)settings.perCallMax)
   .num("per_call_hard_limit", (long)HARD_MAX_PER_CALL)
   .num("volume", (long)settings.volume)
   .boolean("muted", settings.muted)
   .num("infinity_color", (long)settings.infinityColor)
   .num("glow_color", (long)settings.glowColor)
   .num("brightness", (long)settings.brightness)
   .boolean("leds_on", settings.ledsOn)
   .str("webhook_url", settings.webhookUrl)
   .boolean("webhook_token_set", settings.webhookToken.length() > 0)   // secrets are never sent back
   .str("webhook_value", settings.webhookBeanValue ? "beans" : "trigger")
   .str("tz", settings.tz)
   .str("wifi_ssid", settings.wifiSsid)
   .str("version", JB_VERSION)
   .end();
  return o.text();
}

static bool tzValid(const String &tz) {
  if (!tz.length() || tz.length() > 64) return false;
  for (char c : tz) if (!isalnum((unsigned char)c) && !strchr("<>+-,.:/", c)) return false;
  return true;
}

static void handleSettingsPost() {
  if (!webCheckAuth()) return;
  JsonIn j(body);
  if (!bodyIsObject(j)) return;
  long infinityColor = 0, glowColor = 0;
  bool hasInfinity = j.type("infinity_color") != JsonIn::NONE;
  bool hasGlow = j.type("glow_color") != JsonIn::NONE;
  if ((hasInfinity && (!j.getInt("infinity_color", infinityColor) || infinityColor < 0 || infinityColor > 0xffffff)) ||
      (hasGlow && (!j.getInt("glow_color", glowColor) || glowColor < 0 || glowColor > 0xffffff)))
    return webSendError(400, "Colors must be RGB integers from 0 to 16777215.");
  // Check everything first so a bad field changes nothing.
  String url, tz, whTok, whVal;
  bool hasUrl = j.getStr("webhook_url", url), hasTz = j.getStr("tz", tz);
  bool hasTok = j.getStr("webhook_token", whTok), hasVal = j.getStr("webhook_value", whVal);
  url.trim(); whTok.trim();
  if (hasUrl && url.length() && !(url.startsWith("https://") || url.startsWith("http://")))
    return webSendError(400, "webhook_url must start with https:// or http:// (or be empty to turn it off).");
  if (url.length() > 200) return webSendError(400, "webhook_url is too long.");
  if (hasTz && !tzValid(tz)) return webSendError(400, "tz must be a POSIX time zone like EST5EDT,M3.2.0,M11.1.0.");
  if (whTok.length() > 200) return webSendError(400, "webhook_token is too long.");
  if (hasVal && whVal != "beans" && whVal != "trigger") return webSendError(400, "webhook_value must be \"trigger\" or \"beans\".");
  long n; bool b;
  {
    StateLock l;
    if (j.getInt("daily_cap", n))    settings.dailyCap = constrain(n, 1L, (long)MAX_DAILY_CAP);
    if (j.getInt("per_call_max", n)) settings.perCallMax = constrain(n, 1L, (long)HARD_MAX_PER_CALL);
    if (j.getInt("volume", n))       settings.volume = constrain(n, 0L, 100L);
    if (j.getBool("muted", b))       settings.muted = b;
    if (hasInfinity) settings.infinityColor = infinityColor;
    if (hasGlow) settings.glowColor = glowColor;
    if (j.getInt("brightness", n))   settings.brightness = constrain(n, 0L, 100L);
    if (j.getBool("leds_on", b))     settings.ledsOn = b;
    if (hasUrl)                      settings.webhookUrl = url;
    if (hasTok)                      settings.webhookToken = whTok;
    if (hasVal)                      settings.webhookBeanValue = whVal == "beans";
    if (hasTz)                       settings.tz = tz;
    settingsMarkDirty();
  }
  if (hasTz) netApplyTimeZone();
  webSendJson(200, settingsJson());
}

// ---------------------------------------------------------------- key (token)
// Local recovery is intentional. Only the device page should be able to request it in a browser.
static void handleClaim() {
  String host = server.hostHeader();
  host.toLowerCase();
  if (host.endsWith(":80")) host.remove(host.length()-3);
  if ((host != String(HOSTNAME)+".local" && host != WiFi.localIP().toString() &&
       host != WiFi.softAPIP().toString()) || server.header("Origin") != String("http://")+host ||
       server.header("X-Jellybee-Key") != "get") {
    webSendError(403, "Open the Jellybee page directly to get your key.");
    return;
  }
  JsonOut o;
  { StateLock l;
    o.obj().str("token", settings.token).end();
    if (!settings.tokenClaimed) { settings.tokenClaimed = true; settingsMarkDirty(); }
  }
  webSendJson(200, o.text());
}

static void handleNewToken() {
  if (!webCheckAuth()) return;
  JsonOut o;
  {
    StateLock l;
    settings.token = newToken();
    settings.tokenClaimed = true;
    settingsMarkDirty();
    o.obj().str("token", settings.token).end();
  }
  webSendJson(200, o.text());
}

// ---------------------------------------------------------------- Wi-Fi
static void handleWifiSave() {
  if (!netSetupMode() && !webCheckAuth()) return;   // on the setup network, being there is enough
  JsonIn j(body);
  if (!bodyIsObject(j)) return;
  String ssid, pass;
  j.getStr("ssid", ssid); j.getStr("password", pass);
  if (!ssid.length() || ssid.length() > 32) return webSendError(400, "Network name must be 1 to 32 characters.");
  if (pass.length() > 63 || (pass.length() > 0 && pass.length() < 8)) return webSendError(400, "Wi-Fi passwords are 8 to 63 characters (or empty for an open network).");
  if (dispenseBusy()) return webSendError(409, "Busy dispensing; try again in a moment.");
  settingsSaveWifi(ssid, pass);
  sendOk("Saved. Jellybee is restarting to join \"" + ssid + "\". Put your phone back on that network and open http://jellybee.local");
  netRestartSoon();
}

static void handleWifiReset() {
  if (!webCheckAuth()) return;
  if (dispenseBusy()) return webSendError(409, "Busy dispensing; try again in a moment.");
  settingsSaveWifi("", "");
  sendOk("Wi-Fi forgotten. Jellybee is restarting as the \"Jellybee-Setup\" network.");
  netRestartSoon();
}

static void handleScan() {
  if (!netSetupMode() && !webCheckAuth()) return;
  webSendJson(200, netScanJson(server.hasArg("rescan")));
}

// ---------------------------------------------------------------- OTA firmware upload
static String otaError;
static bool otaStarted = false;

class UploadRoute : public RequestHandler {
 public:
  bool canHandle(WebServer &, HTTPMethod m, const String &uri) override { return m == HTTP_POST && uri == "/update"; }
  bool canUpload(WebServer &, const String &uri) override { return uri == "/update"; }
  void upload(WebServer &, const String &, HTTPUpload &u) override {
    if (u.status == UPLOAD_FILE_START) {
      otaError = ""; otaStarted = false;
      if (!tokenMatches(server.header("Authorization"))) { otaError = "401"; return; }
      if (!dispenseSetMaintenance(true)) { otaError = "Busy dispensing."; return; }
      otaStarted = true;
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) otaError = Update.errorString();
    } else if (u.status == UPLOAD_FILE_WRITE && otaStarted && !otaError.length()) {
      if (Update.write(u.buf, u.currentSize) != u.currentSize) otaError = Update.errorString();
    } else if (u.status == UPLOAD_FILE_END && otaStarted && !otaError.length()) {
      if (!Update.end(true)) otaError = Update.errorString();
      else logf("OTA: %u bytes written\n", (unsigned)u.totalSize);
    } else if (u.status == UPLOAD_FILE_ABORTED && otaStarted) {
      Update.abort(); otaError = "Upload aborted.";
    }
  }
  bool handle(WebServer &s, HTTPMethod m, const String &uri) override {
    if (!canHandle(s, m, uri)) return false;
    if (otaError == "401") { server.sendHeader("WWW-Authenticate", "Bearer"); webSendError(401, "Missing or wrong key."); }
    else if (!otaStarted && !otaError.length()) webSendError(400, "Send the .bin as a multipart file upload.");
    else if (otaError.length()) {
      if (otaStarted && Update.isRunning()) Update.abort();
      webSendError(500, "Update failed: " + otaError);
    } else {
      sendOk("Firmware updated. Restarting.");
      netRestartSoon();
      return true;                    // stay in maintenance until the restart
    }
    if (otaStarted) dispenseSetMaintenance(false);
    otaStarted = false;
    return true;
  }
};

// ---------------------------------------------------------------- pages and fallbacks
static void sendPage(const char *html) {
  server.sendHeader("Cache-Control", "no-cache");
  server.sendHeader("X-Frame-Options", "DENY");
  server.send_P(200, "text/html; charset=utf-8", html);
}

static void handleNotFound() {
  if (server.method() == HTTP_OPTIONS) {            // CORS preflight: the key, not the origin, is what protects us
    server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    server.sendHeader("Access-Control-Allow-Headers", "Authorization, Content-Type, Mcp-Session-Id, MCP-Protocol-Version");
    server.sendHeader("Access-Control-Max-Age", "600");
    server.send(204);
    return;
  }
  if (netSetupMode() && server.hostHeader() != WiFi.softAPIP().toString()) {   // captive portal checks from phones
    server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
    server.send(302, "text/plain", "");
    return;
  }
  webSendError(404, "Not found.");
}

void webBegin() {
  const char *headers[] = {"Authorization", "Origin", "X-Jellybee-Key"};
  server.collectHeaders(headers, 3);
  server.enableCORS(true);
  server.on("/", HTTP_GET, [] { sendPage(netSetupMode() && !netConnected() ? PAGE_SETUP : PAGE_MAIN); });
  server.on("/api/docs", HTTP_GET, [] { sendPage(PAGE_API); });
  server.on("/app", HTTP_GET, [] { sendPage(PAGE_MAIN); });
  server.on("/wifi", HTTP_GET, [] { sendPage(PAGE_SETUP); });
  server.on("/api/settings", HTTP_GET, [] { if (webCheckAuth()) webSendJson(200, settingsJson()); });
  webOnBody("/api/settings", HTTP_POST, handleSettingsPost);
  webOnBody("/api/claim", HTTP_POST, handleClaim);
  webOnBody("/api/token", HTTP_POST, handleNewToken);
  webOnBody("/api/dejam", HTTP_POST, [] {
    if (!webCheckAuth()) return;
    JsonIn j(body);
    long level;
    String confirm;
    if (!j.valid() || !j.getInt("level", level) || level < 1 || level > 3 ||
        !j.getStr("confirm", confirm) || confirm != "DEJAM")
      return webSendError(400, "Confirm DEJAM and choose level 1, 2 or 3.");
    if (powerLow() || !queueDejam(level)) return webSendError(409, "Busy or low power.");
    sendOk("Queued");
  });
  webOnBody("/api/sound/preview", HTTP_POST, [] {
    if (!webCheckAuth()) return;
    soundPlay(SOUND_PREVIEW);
    sendOk("");
  });
#ifdef JB_BENCH
  webOnBody("/api/jog", HTTP_POST, [] {
    if (!webCheckAuth()) return;
    if (powerLow()) return webSendError(409, "Low voltage");
    if (!dispenseServiceTurn(STEPS_PER_REV / POCKETS)) return webSendError(409, "Busy");
    sendOk("Queued");
  });
#endif
  webOnBody("/api/wifi", HTTP_POST, handleWifiSave);
  webOnBody("/api/factory/reset", HTTP_POST, [] {
    if (!webCheckAuth()) return;
    if (body != "{\"confirm\":\"RESET\"}") return webSendError(400, "Type RESET to confirm.");
    if (dispenseBusy() || !dispenseSetMaintenance(true)) return webSendError(409, "Wait for Jellybee to finish.");
    if (!clearDevicePreferences()) {
      dispenseSetMaintenance(false);
      return webSendError(500, "Could not clear saved settings.");
    }
    sendOk("Factory reset complete. Reconnect to Jellybee-Setup.");
    // Keep the loop out of request processing and preference saves until reboot.
    delay(1200);
    ESP.restart();
  });
  webOnBody("/api/counts/reset", HTTP_POST, [] {
    if (!webCheckAuth()) return;
    JsonIn j(body);
    String confirm;
    j.getStr("confirm", confirm);
    if (!j.valid() || confirm != "reset counts") return webSendError(400, "Confirm the count reset.");
    if (!resetBeanCounts()) return webSendError(409, "Busy. Wait until Jellybee is idle.");
    sendOk("Bean counts and local history cleared.");
  });
  webOnBody("/api/wifi/reset", HTTP_POST, handleWifiReset);
  server.on("/api/scan", HTTP_GET, handleScan);
  server.addHandler(new UploadRoute());
  apiRegister();
  mcpRegister();
  server.onNotFound(handleNotFound);
  server.begin();
}

void webLoop() { server.handleClient(); }
