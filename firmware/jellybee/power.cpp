#include "power.h"
#include "config.h"

static float volts = 0;
static bool  low = true;
static uint32_t lastSample = 0;

static float sample() {
  uint32_t mv = 0;
  for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(PIN_VSENSE);   // calibrated by the core
  return mv / 16.0f / 1000.0f * VSENSE_SCALE;
}

void powerBegin() {
  if (!HAS_VSENSE) return;
  pinMode(PIN_VSENSE, INPUT);
  volts = sample();
  low = volts < VMIN_MOTOR;
}

void powerUpdate() {
  if (!HAS_VSENSE) return;
  if (millis() - lastSample < 250) return;
  lastSample = millis();
  volts = volts * 0.7f + sample() * 0.3f;   // light smoothing; a dip while the motor starts should not flicker the LEDs
  if (low && volts >= VMIN_RECOVER) low = false;
  else if (!low && volts < VMIN_MOTOR) low = true;
}

float powerVolts() { return volts; }
bool  powerLow() { return HAS_VSENSE && low; }
