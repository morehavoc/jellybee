// Service console. Only reachable with the XIAO's own USB plugged in, which means main power is off (they are never
// connected together), so motor commands will normally report "driver not answering"; they are here for the bench.
#include "console.h"
#include "config.h"
#include "settings.h"
#include "dispense.h"
#include "api.h"
#include "beam.h"
#include "power.h"
#include "net.h"
#include "util.h"
#include <WiFi.h>

static String line;

static void runCommand(String cmd) {
  cmd.trim();
  int sp = cmd.indexOf(' ');
  String c = sp < 0 ? cmd : cmd.substring(0, sp);
  int arg = sp < 0 ? 0 : cmd.substring(sp + 1).toInt();
  if (c == "status") {
    Serial.println(apiStatusJson());
  } else if (c == "d") {
    DispenseRequest r;
    r.count = arg; r.source = "console"; r.reason = "service"; r.service = true;
    StartResult s = dispenseStart(r);
    Serial.printf("%d %s %s\n", s.http, s.entry.id, s.error.c_str());
  } else if (c == "p") dispenseServiceTurn(STEPS_PER_REV / POCKETS);
  else if (c == "r") dispenseServiceTurn(STEPS_PER_REV);
  else if (c == "stop") dispenseStop();
  else if (c == "beam") {
    uint32_t t = millis(); int last = -1;
    while (millis() - t < 5000) {
      int v = digitalRead(PIN_BEAM);
      if (v != last) { Serial.println(v == beamIdleLevel() ? "clear" : "BLOCKED"); last = v; }
      delay(1);
    }
  } else if (c == "cfg") {
    StateLock l;
    Serial.printf("Jellybee %s. %ld steps/turn, %d pockets, %.0f deg/s, %u mA, park %ld, dry %d pockets, min bean %lu us\n",
                  JB_VERSION, STEPS_PER_REV, POCKETS, DEG_PER_SEC, MOTOR_MA, PARK_STEPS, DRY_POCKETS, (unsigned long)MIN_BEAN_US);
    Serial.printf("beam idle %s, beans seen since boot %lu (long %lu, short pulses %lu, lost edges %lu)\n",
                  beamIdleLevel() ? "HIGH" : "LOW", (unsigned long)beamBeans, (unsigned long)beamLongBeans,
                  (unsigned long)beamShortPulses, (unsigned long)beamLostEdges);
    if (HAS_VSENSE) Serial.printf("input %.2f V%s, ", powerVolts(), powerLow() ? " (LOW)" : "");
    else Serial.print("input unmonitored, ");
    Serial.printf("wifi \"%s\" %s %s\n", settings.wifiSsid.c_str(),
                  netConnected() ? WiFi.localIP().toString().c_str() : "not connected", netSetupMode() ? "(setup AP up)" : "");
    Serial.printf("cap %d/day, %d/call, today %lu, total %lu; volume %d%s; LEDs %s %d%%; webhook %s; tz %s; key claimed: %s\n",
                  settings.dailyCap, settings.perCallMax, (unsigned long)counters.today, (unsigned long)counters.total,
                  settings.volume, settings.muted ? " muted" : "", settings.ledsOn ? "on" : "off", settings.brightness,
                  settings.webhookUrl.length() ? settings.webhookUrl.c_str() : "off", settings.tz.c_str(), settings.tokenClaimed ? "yes" : "no");
  } else if (c == "token") {
    // Recovery path when every browser has lost the key: needs the USB cable, so physical access.
    StateLock l;
    Serial.printf("API key: %s\n", settings.token.c_str());
  } else {
    Serial.println("commands: status | d N | p | r | stop | beam | cfg | token");
  }
}

void consoleLoop() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') {
      if (line.length()) {
        if (dispenseBusy() && line != "stop") dispenseStop();   // like the bench: any line during a move stops it
        else runCommand(line);
      }
      line = "";
    } else if (line.length() < 64) line += ch;
  }
}
