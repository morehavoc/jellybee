// Bee-themed light patterns. One task renders a frame LED_FPS times a second, so the patterns keep running while
// the web server blocks (for example during a "wait": true dispense).
#include "leds.h"
#include "config.h"
#include "settings.h"
#include "power.h"
#include "beam.h"
#include "util.h"
#include <driver/rmt_tx.h>

struct RGB { float r, g, b; };
static RGB rgb(uint32_t c) {
  return {float((c >> 16) & 255), float((c >> 8) & 255), float(c & 255)};
}
// Only the LED task accesses these frame colors.
static RGB infinityTint, glowTint, headTint;
static const RGB WARM = {255, 190, 110}, AMBER = {255, 100, 0},
                 RED = {255, 0, 0}, EMBER = {255, 45, 0}, BLUE = {20, 70, 255}, OFF = {0, 0, 0};

static RGB px[LED_TOTAL];
static rmt_symbol_word_t frame[LED_TOTAL * 24];
static rmt_channel_handle_t channel;
static rmt_encoder_handle_t encoder;
static volatile bool dispensing = false, setupMode = false;
static volatile LedError err = LED_ERR_NONE;
static volatile uint32_t errSince = 0;

void ledsSetDispensing(bool on) { dispensing = on; if (on) err = LED_ERR_NONE; }
void ledsSetError(LedError e) { err = e; errSince = millis(); }
void ledsSetSetupMode(bool on) { setupMode = on; }

static RGB mix(RGB a, RGB b, float k) { return {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k}; }
static RGB mul(RGB a, float k) { return {a.r * k, a.g * k, a.b * k}; }
static void add(RGB &a, RGB b) { a.r += b.r; a.g += b.g; a.b += b.b; }
static float wave(float t, float period) { return 0.5f - 0.5f * cosf(2 * PI * t / period); }   // 0..1, smooth

static RGB &rim(int i) { return px[RIM_START + i]; }
static RGB &fig(int pathPos) { return px[FIG8_START + pathPos]; }

// A bee with a fading tail at fractional position `pos` along the figure-eight path.
static void drawBee(float pos, float level, int tail) {
  for (int i = 0; i < FIG8_STEPS; i++) {
    float d = fmodf(pos - i + FIG8_STEPS, FIG8_STEPS);   // how far behind the head this LED is
    float k = 0;
    if (d < tail) k = (1 - d / tail) * (1 - d / tail);
    else if (d > FIG8_STEPS - 1) k = d - (FIG8_STEPS - 1);   // the LED the head is moving onto fades in
    if (k > 0) add(fig(beeOffset(i)), mul(mix(infinityTint, headTint, k), k * level));
  }
}

static void renderIdle(float t) {
  float breath = 0.18f + 0.22f * wave(t, 6.0f);
  for (int i = 0; i < RIM_COUNT; i++) rim(i) = mul(glowTint, breath);
  for (int i = 0; i < FIG8_COUNT; i++) fig(i) = mul(infinityTint, 0.05f);
  drawBee(fmodf(t / 5.0f, 1.0f) * FIG8_STEPS, 0.8f, 4);
}

static void renderDispensing(float t) {
  for (int i = 0; i < RIM_COUNT; i++)
    rim(i) = mul(glowTint, 0.45f + 0.25f * sinf(2 * PI * ((float)i / RIM_COUNT - t)));
  for (int i = 0; i < FIG8_COUNT; i++) fig(i) = mul(infinityTint, 0.08f);
  drawBee(fmodf(t, 1.0f) * FIG8_STEPS, 1.0f, 5);
}

static void renderAll(RGB c) {
  for (int i = 0; i < RIM_COUNT; i++) rim(i) = c;
  for (int i = 0; i < FIG8_COUNT; i++) fig(i) = c;
}

// "Needs a USB-C charger": rim dark, the figure eight slowly fills with ember red, holds, goes dark. Nothing
// else breathes or blinks this slowly in one direction, so it reads differently from a jam.
static void renderLowPower(float t) {
  float c = fmodf(t, 4.5f);
  float filled = c < 3.0f ? c / 3.0f * FIG8_COUNT : (c < 3.5f ? FIG8_COUNT : 0);
  for (int i = 0; i < FIG8_COUNT; i++) fig(i) = mul(EMBER, 0.6f * constrain(filled - i, 0.0f, 1.0f));
}

static void renderSetup(float t) {
  float pos = fmodf(t / 2.0f, 1.0f) * RIM_COUNT;
  for (int i = 0; i < RIM_COUNT; i++) {
    float d = fmodf(pos - i + RIM_COUNT, RIM_COUNT);
    rim(i) = mul(BLUE, d < 3 ? 0.7f * (1 - d / 3) : 0);
  }
  for (int i = 0; i < FIG8_COUNT; i++) fig(i) = mul(BLUE, 0.05f + 0.10f * wave(t, 3.0f));
}

static void encode(float scale) {
  // Power cap: about 60 mA per LED at full white, so scale the whole frame down if it would draw too much.
  float ma = 0;
  for (int i = 0; i < LED_TOTAL; i++) {
    px[i] = {constrain(px[i].r * scale, 0.f, 255.f), constrain(px[i].g * scale, 0.f, 255.f), constrain(px[i].b * scale, 0.f, 255.f)};
    ma += (px[i].r + px[i].g + px[i].b) / 765.0f * LED_MA_FULL_WHITE;
  }
  float cap = ma > LED_MAX_MA ? LED_MAX_MA / ma : 1.0f;
  for (int i = 0; i < LED_TOTAL; i++) {
    uint32_t grb = ((uint32_t)(px[i].g * cap) << 16) | ((uint32_t)(px[i].r * cap) << 8) | (uint32_t)(px[i].b * cap);
    for (int j = 0; j < 24; j++) {
      rmt_symbol_word_t &s = frame[i * 24 + j];
      s.level0 = 1; s.level1 = 0;
      s.duration0 = (grb & (1UL << (23 - j))) ? 16 : 7;   // 20 MHz ticks: 0.8 / 0.35 us high
      s.duration1 = 25 - s.duration0;
    }
  }
}

static void ledTask(void *) {
  uint32_t seenBeans = beamBeans;
  float flash = 0;
  TickType_t wake = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(1000 / LED_FPS));
    // Wrap hourly: a float of seconds since boot gets too coarse for smooth motion after a few days. Every pattern
    // period below divides 3600 s, so the wrap is invisible.
    float t = (millis() % 3600000UL) / 1000.0f;
    for (int i = 0; i < LED_TOTAL; i++) px[i] = OFF;

    bool on; int bright;
    { StateLock l;
      on = settings.ledsOn; bright = settings.brightness;
      infinityTint = rgb(settings.infinityColor);
      glowTint = rgb(settings.glowColor);
      headTint = settings.infinityColor == DEFAULT_HONEY ? WARM : infinityTint;
    }
    if (beamBeans != seenBeans) { seenBeans = beamBeans; flash = 1.0f; }   // "bean dropped" sparkle
    flash *= 0.85f;                                                        // ~0.3 s decay at 40 fps

    if (err != LED_ERR_NONE && millis() - errSince > ERROR_SHOW_MS) err = LED_ERR_NONE;
    if (setupMode && !dispensing && !powerLow() && err == LED_ERR_NONE && millis() % 15000 < 3000) renderSetup(t);
    else if (dispensing) renderDispensing(t);
    else if (powerLow()) renderLowPower(t);
    else if (err == LED_ERR_JAM) renderAll(mul(RED, 0.1f + 0.6f * wave(t, 1.0f)));
    else if (err == LED_ERR_EMPTY) renderAll(fmodf(t, 1.0f) < 0.5f ? mul(AMBER, 0.5f) : OFF);
    else renderIdle(t);
    if (flash > 0.02f) {
      for (int i = 0; i < RIM_COUNT; i++) add(rim(i), mul(WARM, flash));
      for (int i = 0; i < FIG8_COUNT; i++) add(fig(i), mul(WARM, flash * 0.5f));
    }

    encode(on ? bright / 100.0f : 0.0f);
    rmt_transmit_config_t tc = {};
    if (rmt_transmit(channel, encoder, frame, sizeof frame, &tc) == ESP_OK) rmt_tx_wait_all_done(channel, 100);
  }
}

// The IDF RMT driver directly, with the timing proven by diffuser.ino (20 MHz ticks). The Arduino wrapper also links
// the receive side, which costs flash the OTA slot does not have.
void ledsBegin() {
  rmt_tx_channel_config_t cfg = {};
  cfg.gpio_num = (gpio_num_t)PIN_LED;
  cfg.clk_src = RMT_CLK_SRC_DEFAULT;
  cfg.resolution_hz = 20000000;
  cfg.mem_block_symbols = 96;      // two blocks: half the refill interrupts, so Wi-Fi is less likely to garble a frame
  cfg.trans_queue_depth = 1;
  rmt_copy_encoder_config_t ec = {};
  if (rmt_new_tx_channel(&cfg, &channel) != ESP_OK) {
    cfg.mem_block_symbols = 48;
    if (rmt_new_tx_channel(&cfg, &channel) != ESP_OK) { logf("LEDs: RMT init failed\n"); return; }
  }
  if (rmt_new_copy_encoder(&ec, &encoder) != ESP_OK || rmt_enable(channel) != ESP_OK) { logf("LEDs: RMT init failed\n"); return; }
  xTaskCreate(ledTask, "leds", 4096, nullptr, 2, nullptr);
}
