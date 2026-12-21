#include "settings.h"
#include "config.h"
#include "util.h"
#include <Preferences.h>
#include <time.h>
#include <esp_random.h>

Settings settings;
Counters counters;

static Preferences prefs;
static volatile bool settingsDirty = false, countersDirty = false;

String newToken() {
  // 24 chars from a 32-letter alphabet without look-alikes: 120 bits, easy to read aloud or retype.
  static const char abc[] = "abcdefghjkmnpqrstuvwxyz23456789";
  String t;
  for (int i = 0; i < 24; i++) t += abc[esp_random() % 31];
  return t;
}

void settingsLoad() {
  prefs.begin("jellybee", false);
  settings.wifiSsid     = prefs.getString("ssid", "");
  settings.wifiPass     = prefs.getString("pass", "");
  settings.token        = prefs.getString("token", "");
  settings.tokenClaimed = prefs.getBool("claimed", false);
  settings.dailyCap     = prefs.getInt("cap", DEFAULT_DAILY_CAP);
  settings.perCallMax   = prefs.getInt("percall", DEFAULT_PER_CALL);
  settings.volume       = prefs.getInt("vol", DEFAULT_VOLUME);
  settings.muted        = prefs.getBool("mute", false);
  settings.infinityColor = prefs.getUInt("infinity", DEFAULT_HONEY);
  settings.glowColor = prefs.getUInt("glow", DEFAULT_HONEY);
  settings.brightness   = prefs.getInt("bright", DEFAULT_BRIGHTNESS);
  settings.ledsOn       = prefs.getBool("ledson", true);
  settings.webhookUrl   = prefs.getString("whurl", "");
  settings.webhookToken = prefs.getString("whtok", "");
  settings.webhookBeanValue = prefs.getBool("whbeans", false);
  settings.tz           = prefs.getString("tz", DEFAULT_TZ);
  counters.today = prefs.getUInt("today", 0);
  counters.day   = prefs.getUInt("day", 0);
  counters.total = prefs.getUInt("total", 0);

  // Clamp in case an older or hand-edited value is out of range.
  settings.dailyCap   = constrain(settings.dailyCap, 1, MAX_DAILY_CAP);
  settings.perCallMax = constrain(settings.perCallMax, 1, HARD_MAX_PER_CALL);
  settings.volume     = constrain(settings.volume, 0, 100);
  settings.brightness = constrain(settings.brightness, 0, 100);

  if (settings.token.length() < 16) {          // first boot: make a key, unclaimed until someone opens the page
    settings.token = newToken();
    settings.tokenClaimed = false;
    prefs.putString("token", settings.token);
    prefs.putBool("claimed", false);
  }
}

// Caller holds maintenance mode and restarts without returning to the save loop.
bool clearDevicePreferences() {
  StateLock l;
  if (!prefs.clear()) return false;
  settingsDirty = countersDirty = false;
  return true;
}

void settingsMarkDirty() { settingsDirty = true; }
void countersMarkDirty() { countersDirty = true; }

void settingsSaveIfIdle(bool motorBusy) {
  if (motorBusy) return;
  if (settingsDirty) {
    settingsDirty = false;
    prefs.putString("token", settings.token);
    prefs.putBool("claimed", settings.tokenClaimed);
    prefs.putInt("cap", settings.dailyCap);
    prefs.putInt("percall", settings.perCallMax);
    prefs.putInt("vol", settings.volume);
    prefs.putBool("mute", settings.muted);
    prefs.putUInt("infinity", settings.infinityColor);
    prefs.putUInt("glow", settings.glowColor);
    prefs.putInt("bright", settings.brightness);
    prefs.putBool("ledson", settings.ledsOn);
    prefs.putString("whurl", settings.webhookUrl);
    prefs.putString("whtok", settings.webhookToken);
    prefs.putBool("whbeans", settings.webhookBeanValue);
    prefs.putString("tz", settings.tz);
  }
  if (countersDirty) {
    countersDirty = false;
    prefs.putUInt("today", counters.today);
    prefs.putUInt("day", counters.day);
    prefs.putUInt("total", counters.total);
  }
}

void settingsSaveWifi(const String &ssid, const String &pass) {
  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  settings.wifiSsid = ssid;
  settings.wifiPass = pass;
}

uint32_t todayKey() {
  time_t now = time(nullptr);
  if (now < 1700000000) return 0;              // clock not set by NTP yet
  struct tm t;
  localtime_r(&now, &t);
  return (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday;
}

void rollDayIfNeeded() {
  uint32_t k = todayKey();
  // Unknown time keeps the stored day, so a reboot without Wi-Fi cannot reset the daily cap.
  if (k && k != counters.day) {
    counters.day = k;
    counters.today = 0;
    countersMarkDirty();
  }
}
