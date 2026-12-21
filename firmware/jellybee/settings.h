// Settings and counters kept in flash (Preferences, namespace "jellybee").
#pragma once
#include <Arduino.h>

struct Settings {
  String wifiSsid, wifiPass;
  String token;            // API key; Bearer token for the page, REST, MCP and OTA
  bool   tokenClaimed = false;
  int    dailyCap   = 0;
  int    perCallMax = 0;
  int    volume     = 0;   // 0..100
  bool   muted      = false;
  uint32_t infinityColor, glowColor; // packed RGB
  int    brightness = 0;   // 0..100
  bool   ledsOn     = true;
  String webhookUrl, webhookToken;
  bool   webhookBeanValue = false;   // false: value 1 per trigger; true: value = beans
  String tz;               // POSIX TZ string
};

struct Counters {
  uint32_t today = 0;      // beans counted today (local date)
  uint32_t day = 0;        // YYYYMMDD that `today` belongs to; 0 = not known yet
  uint32_t total = 0;      // all-time beans
};

extern Settings settings;
extern Counters counters;

void settingsLoad();
bool clearDevicePreferences();
// Flash writes stall the cache, which would delay the beam interrupt mid-dispense, so changes are only marked
// here and written by the main loop while the motor is idle.
void settingsMarkDirty();
void countersMarkDirty();
void settingsSaveIfIdle(bool motorBusy);
void settingsSaveWifi(const String &ssid, const String &pass);   // immediate: always followed by a reboot
String newToken();
uint32_t todayKey();       // local YYYYMMDD, or 0 before NTP time is known
void rollDayIfNeeded();    // zero `today` when the local date has moved on
