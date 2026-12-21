// Wi-Fi: station mode with the saved network, or the open "Jellybee-Setup" access point with a captive portal.
#pragma once
#include <Arduino.h>

void netBegin();            // after settingsLoad()
void netLoop();             // call from loop(): DNS for the portal, boot timeout, retries, mDNS/NTP once connected
bool netSetupMode();        // the setup access point is up
bool netConnected();
void netApplyTimeZone();    // after the tz setting changes
void netRestartSoon();      // reboot in about a second (lets the HTTP reply get out first)
String netScanJson(bool rescan);   // nearby networks for the setup page, as a JSON array; rescan starts a new scan
