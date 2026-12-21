#include "net.h"
#include "config.h"
#include "settings.h"
#include "leds.h"
#include "util.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <lwip/sockets.h>
#include "json.h"

static int dnsSock = -1;
static bool apUp = false, servicesUp = false;

// Captive-portal DNS: answer every A query with our own address so phones open the setup page.
// (A few lines with a UDP socket instead of the DNSServer library, which pulls in AsyncUDP: flash is tight.)
static void dnsStart() {
  dnsSock = socket(AF_INET, SOCK_DGRAM, 0);
  if (dnsSock < 0) return;
  sockaddr_in a = {};
  a.sin_family = AF_INET; a.sin_port = htons(53); a.sin_addr.s_addr = htonl(INADDR_ANY);
  if (bind(dnsSock, (sockaddr *)&a, sizeof a) < 0) { close(dnsSock); dnsSock = -1; return; }
  fcntl(dnsSock, F_SETFL, O_NONBLOCK);
}

static void dnsStop() { if (dnsSock >= 0) close(dnsSock); dnsSock = -1; }

static void dnsPoll() {
  uint8_t q[512];
  sockaddr_in from; socklen_t fl = sizeof from;
  int n = recvfrom(dnsSock, q, sizeof q - 16, 0, (sockaddr *)&from, &fl);
  if (n < 12 || (q[2] & 0x80) || q[4] != 0 || q[5] != 1) return;      // only plain queries with one question
  int i = 12;
  while (i < n && q[i]) i += q[i] + 1;                                   // skip the name
  if (i + 5 > n) return;
  bool isA = q[i + 1] == 0 && q[i + 2] == 1;
  i += 5;                                                                // end of the question
  q[2] = 0x84 | (q[2] & 0x01); q[3] = 0x80;                              // response, authoritative, no error
  q[6] = 0; q[7] = isA ? 1 : 0; q[8] = q[9] = q[10] = q[11] = 0;
  if (isA) {
    IPAddress ip = WiFi.softAPIP();
    const uint8_t ans[] = {0xC0, 0x0C, 0, 1, 0, 1, 0, 0, 0, 60, 0, 4, ip[0], ip[1], ip[2], ip[3]};
    memcpy(q + i, ans, sizeof ans);
    i += sizeof ans;
  }
  sendto(dnsSock, q, i, 0, (sockaddr *)&from, fl);
}
static uint32_t bootMs = 0, lastRetry = 0, restartAt = 0;

static void startAp() {
  if (apUp) return;
  // Automatic reconnects would keep the radio hopping channels and drop phones on the portal; netLoop retries instead.
  WiFi.setAutoReconnect(false);
  WiFi.disconnect();
  WiFi.mode(WIFI_AP_STA);                                               // the STA side scans and retries
  WiFi.setSleep(false);
  WiFi.softAP(SETUP_SSID);                                              // open: the recipients just join it
  delay(100);
  dnsStart();
  WiFi.scanNetworks(true);
  apUp = true;
  ledsSetSetupMode(true);
  logf("setup access point \"%s\" up at %s\n", SETUP_SSID, WiFi.softAPIP().toString().c_str());
}

static void stopAp() {
  if (!apUp) return;
  dnsStop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apUp = false;
  ledsSetSetupMode(false);
  logf("setup access point off\n");
}

void netApplyTimeZone() {
  String tz;
  { StateLock l; tz = settings.tz; }
  configTzTime(tz.c_str(), "pool.ntp.org", "time.nist.gov", "time.google.com");
}

void netBegin() {
  WiFi.persistent(false);              // credentials live in our own Preferences
  WiFi.setHostname(HOSTNAME);
  bootMs = millis();
  if (!settings.wifiSsid.length()) { startAp(); return; }
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);                // modem sleep makes mDNS miss queries; this runs on mains power anyway
  WiFi.setAutoReconnect(true);
  WiFi.begin(settings.wifiSsid.c_str(), settings.wifiPass.c_str());
  logf("joining \"%s\"\n", settings.wifiSsid.c_str());
}

void netLoop() {
  if (restartAt && (long)(millis() - restartAt) > 0) ESP.restart();
  if (apUp && dnsSock >= 0) dnsPoll();
  bool hasSaved = settings.wifiSsid.length() > 0;
  if (WiFi.isConnected()) {
    if (!servicesUp) {
      servicesUp = true;
      logf("Wi-Fi up: %s, http://%s.local\n", WiFi.localIP().toString().c_str(), HOSTNAME);
      MDNS.begin(HOSTNAME);
      MDNS.addService("http", "tcp", 80);
      netApplyTimeZone();
    }
    if (apUp && WiFi.softAPgetStationNum() == 0) {          // saved network came back; nobody is using the portal
      stopAp();
      WiFi.setAutoReconnect(true);
    }
    return;
  }
  if (!hasSaved) return;
  if (!apUp && !servicesUp && millis() - bootMs > WIFI_BOOT_TIMEOUT_MS) {
    logf("could not join \"%s\" in %lu s: starting the setup access point\n", settings.wifiSsid.c_str(), WIFI_BOOT_TIMEOUT_MS / 1000);
    startAp();
    lastRetry = millis();
  }
  // Retrying makes the radio hop channels, which drops anyone on the portal, so only retry when it is empty.
  if (apUp && millis() - lastRetry > WIFI_RETRY_MS && WiFi.softAPgetStationNum() == 0) {
    lastRetry = millis();
    WiFi.begin(settings.wifiSsid.c_str(), settings.wifiPass.c_str());
  }
}

bool netSetupMode() { return apUp; }
bool netConnected() { return WiFi.isConnected(); }
void netRestartSoon() { restartAt = millis() + 1200; if (!restartAt) restartAt = 1; }

String netScanJson(bool rescan) {
  JsonOut o;
  o.arr();
  int n = WiFi.scanComplete();
  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    bool dup = !ssid.length();
    for (int k = 0; k < i && !dup; k++) dup = WiFi.SSID(k) == ssid;   // one entry per name (mesh routers repeat it)
    if (dup) continue;
    o.obj().str("ssid", ssid).num("rssi", (long)WiFi.RSSI(i)).boolean("open", WiFi.encryptionType(i) == WIFI_AUTH_OPEN).end();
  }
  if (n == WIFI_SCAN_FAILED || (rescan && n >= 0)) WiFi.scanNetworks(true);   // read the old results first: a new scan clears them
  return o.end().text();
}
