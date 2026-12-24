// Jellybee production firmware: every constant someone might need to change lives here.
// Board: Seeed XIAO ESP32-C6. Wiring: Loose/notes/jellybee-wiring.md.
#pragma once
#include <Arduino.h>

#define JB_VERSION "1.0.0-rc17"

// ---------------------------------------------------------------- pins
constexpr bool HAS_VSENSE = false; // J18 left open on the assembled board
constexpr int PIN_VSENSE   = D0;   // 9 V rail through 100k/10k divider
constexpr int PIN_BEAM     = D1;   // break-beam receiver (INPUT_PULLUP; idle level learned at boot)
constexpr int PIN_LED      = D2;   // WS2812B data, through the AHCT125 buffer
constexpr int PIN_EN       = D3;   // TMC2209 EN, LOW = motor on
constexpr int PIN_STEP     = D4;
constexpr int PIN_DIR      = D5;
constexpr int PIN_UART_TX  = D6;   // through 1 k to PDN/UART
constexpr int PIN_UART_RX  = D7;   // straight to PDN/UART
constexpr int PIN_I2S_BCLK = D8;
constexpr int PIN_I2S_LRC  = D9;
constexpr int PIN_I2S_DIN  = D10;

// ---------------------------------------------------------------- motor and metering (bench v0.12, tuned on real beans)
constexpr long     STEPS_PER_REV   = 1600;   // 200-step motor x 8 microsteps
constexpr int      POCKETS         = 8;
constexpr float    DEG_PER_SEC     = 60.0f;  // the StallGuard threshold below is only valid at this speed
constexpr uint16_t MOTOR_MA        = 1300;   // RMS current set over UART (motor rated 2 A); 1000 stalled under a heavy bean load
constexpr uint32_t ENABLE_SETTLE_MS = 300;   // StealthChop tunes at standstill; 5 ms made the first move rattle
constexpr long PRE_REVERSE_STEPS = (STEPS_PER_REV * 30 + 180) / 360; // nearest step to 30 degrees
constexpr uint32_t PRE_PAUSE_MS = 100;
constexpr long     PARK_STEPS      = 40;     // extra steps after the last bean so the disc stops between pockets
constexpr int      DRY_POCKETS     = 4;      // consecutive pocket pitches without a drop trigger recovery
constexpr long     BUDGET_EXTRA_POCKETS = 3; // travel budget per request = (count + 3) pockets
constexpr int      JAM_LADDER_MAX  = 5;      // 1 reverse 45 deg, 2 shimmy 30 deg, 3 back 90 and return, 4 back 90, 5 shimmy back 60, forward 40; then give up
constexpr int      JAM_MAX_TRIPS   = 6;      // trips spread out over one request also end it as jammed
constexpr int      SG_WINDOW       = 15;     // StallGuard rolling window (one reading every 100 ms)
constexpr int      SG_TRIP_MEAN    = 64;     // Dec 12 jam averages reached 62.9
constexpr bool     SG_TRIP_ON      = false;  // threshold was tuned at 1000 mA and missed real jams; missed drops trigger recovery
constexpr uint32_t MIN_BEAN_US     = 1000;   // shorter blips are noise; 1014 us was a real grazing bean
constexpr uint32_t LATE_BEAN_MS    = 400;    // after stopping, wait for a falling bean to clear the beam
constexpr int      HARD_MAX_PER_CALL = 40;   // the mechanism's own limit, whatever the settings say

// The motor task sleeps through most of each step gap so Wi-Fi and the web server get the CPU (the C6 has
// one core), then spins for the last part so each step edge is on time.
constexpr uint32_t STEP_SPIN_MARGIN_US = 1500;

// ---------------------------------------------------------------- power
constexpr float VSENSE_SCALE   = 11.0f;  // (100k + 10k) / 10k
constexpr float VMIN_MOTOR     = 8.5f;   // below this the charger is not giving 9 V: refuse to move
constexpr float VMIN_RECOVER   = 8.7f;   // hysteresis before the charger pattern clears

// ---------------------------------------------------------------- LEDs
// One 50-LED WS2812B fairy string, GRB. Chain as mounted (counts not final, see the wiring note):
// LED 0 unused, then the rim ring, then 2 unused, then the figure eight, then the rest unused.
constexpr int LED_TOTAL  = 50;
constexpr int RIM_START  = 1;    // first rim LED: just right of the bean ramp, seen from the ramp
constexpr int RIM_COUNT  = 16;   // goes all the way round
constexpr int FIG8_START = RIM_START + RIM_COUNT + 2;
constexpr int FIG8_COUNT = 15;
// Seven LEDs per loop and a shared center. Offsets are zero-based in wire order.
constexpr int FIG8_CENTER = 2; // Third front LED, chain index 21. Confirmed on mounted string.
constexpr int FIG8_STEPS = FIG8_COUNT + 1;
constexpr int beeOffset(int step) {
  return step == FIG8_CENTER + 8 ? FIG8_CENTER : step - (step > FIG8_CENTER + 8);
}
static_assert(FIG8_CENTER >= 0 && FIG8_CENTER <= 7 && FIG8_COUNT == 15, "Check crossing geometry");
static_assert(FIG8_START + FIG8_COUNT <= LED_TOTAL, "LED layout runs past the end of the string");

constexpr int LED_MA_FULL_WHITE = 60;    // per LED, all three channels at 255
constexpr int LED_MAX_MA        = 1500;  // total budget; frames over this are scaled down
constexpr int LED_FPS           = 40;
constexpr uint32_t ERROR_SHOW_MS = 30UL * 60 * 1000;  // jam/empty pattern stays this long unless a dispense clears it

// ---------------------------------------------------------------- sound
constexpr int AUDIO_RATE      = 48000;
constexpr int CHIME_PEAK_FULL = 12800;   // volume 100; volume 50 gives 6400, the bench "normal" level

// ---------------------------------------------------------------- network and API
constexpr const char *HOSTNAME   = "jellybee";
constexpr const char *SETUP_SSID = "Jellybee-Setup";
constexpr uint32_t WIFI_BOOT_TIMEOUT_MS = 60000;   // saved network fails this long at boot -> setup AP
constexpr uint32_t WIFI_RETRY_MS        = 180000;  // while in the setup AP, retry the saved network this often
constexpr size_t   MAX_BODY        = 4096;         // larger request bodies get 413
constexpr int      HISTORY_LEN     = 50;
constexpr uint32_t WAIT_MAX_MS     = 60000;        // "wait": true blocks at most this long
constexpr const char *DEFAULT_TZ   = "PST8PDT,M3.2.0,M11.1.0";  // America/Los_Angeles
constexpr uint32_t DEFAULT_HONEY = 0xff8c0a;

// Settings defaults and limits
constexpr int DEFAULT_DAILY_CAP   = 30;
constexpr int MAX_DAILY_CAP       = 500;
constexpr int DEFAULT_PER_CALL    = 10;
constexpr int DEFAULT_VOLUME      = 50;
constexpr int DEFAULT_BRIGHTNESS  = 40;
