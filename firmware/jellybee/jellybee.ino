// Jellybee production firmware (see README.md in this folder). Board: Seeed XIAO ESP32-C6.
//
// Tasks (one CPU core, so priorities matter):
//   motor    prio 20  dispense jobs; sleeps between steps, spins only for the last part of each gap  (dispense.cpp)
//   sound    prio 3   plays the precomputed chime                                                   (sound.cpp)
//   leds     prio 2   40 fps animation                                                              (leds.cpp)
//   webhook  prio 1   outgoing HTTP, retries                                                        (webhook.cpp)
//   loop     prio 1   web server, Wi-Fi upkeep, voltage, console, saving settings                   (this file)
#include "config.h"
#include "settings.h"
#include "beam.h"
#include "motor.h"
#include "dispense.h"
#include "leds.h"
#include "sound.h"
#include "power.h"
#include "net.h"
#include "web.h"
#include "webhook.h"
#include "console.h"
#include "util.h"

SemaphoreHandle_t stateMutex;

void setup() {
  motorBegin();                        // EN high first: the motor must never twitch at power-up
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);            // no USB host most of the time: printing must never wait
  stateMutex = xSemaphoreCreateRecursiveMutex();
  logf("\nJellybee %s\n", JB_VERSION);

  settingsLoad();                      // before sound, so mute and volume apply to the very first sound
  beamBegin();                         // learns the clear level: keep the chute clear while it starts
  powerBegin();
  soundBegin();                        // large buffers first, while the heap is still in one piece
  ledsBegin();
  dispenseBegin();
  webhookBegin();
  netBegin();
  webBegin();
  if (!settings.tokenClaimed) logf("API key not claimed yet: open the page to get it\n");
}

void loop() {
  webLoop();
  netLoop();
  powerUpdate();
  consoleLoop();
  settingsSaveIfIdle(dispenseBusy());
  delay(2);
}
