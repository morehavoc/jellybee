// WS2812B fairy string over RMT on D2 (as proven by diffuser/diffuser.ino): rim ring + figure-eight track.
#pragma once
#include <Arduino.h>

enum LedError { LED_ERR_NONE, LED_ERR_JAM, LED_ERR_EMPTY };

void ledsBegin();                  // starts the animation task
void ledsSetDispensing(bool on);
void ledsSetError(LedError e);     // shown for ERROR_SHOW_MS, or until the next dispense
void ledsSetSetupMode(bool on);    // Wi-Fi setup access point is up
// Low voltage is read from power.h directly; bean flashes come from beam.h's counter.
