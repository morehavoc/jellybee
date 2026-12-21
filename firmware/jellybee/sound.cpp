// The waveforms are synthesised once at boot, before I2S starts: computing sine samples while playing made the
// bench speaker tick. Playback only copies the mono buffer to stereo in small chunks and scales it by the volume
// (an integer multiply), so a volume change takes effect at once with nothing to re-render.
// I2S is set up with the IDF driver directly, exactly as ESP_I2S configures it for chime.ino (Philips standard,
// 6 x 240-frame DMA buffers, auto-clear so an idle amp gets silence); the wrapper alone cost ~10 KB of flash.
#include "sound.h"
#include "config.h"
#include "settings.h"
#include "util.h"
#include <driver/i2s_std.h>

static i2s_chan_handle_t tx = nullptr;
static int16_t *chime = nullptr, *miss = nullptr;
static size_t chimeLen = 0, missLen = 0;
static QueueHandle_t queue;
static bool ok = false;

// Notes laid out like chime.ino: 200 ms tones (10 ms attack, 50 ms release) starting every 250 ms.
static int16_t *render(const int *hz, int notes, int noteLen, int spacing, int peak, size_t &len) {
  len = (size_t)(notes - 1) * spacing + noteLen;
  int16_t *buf = (int16_t *)calloc(len, sizeof(int16_t));
  if (!buf) return nullptr;
  for (int note = 0; note < notes; note++) {
    for (int n = 0; n < noteLen; n++) {
      float env = min(1.f, min(n / (noteLen / 20.f), (noteLen - 1 - n) / (noteLen / 4.f)));
      buf[note * spacing + n] = (int16_t)lroundf(peak * env * sinf(2 * PI * hz[note] * n / (float)AUDIO_RATE));
    }
  }
  return buf;
}

static void writeAll(const uint8_t *p, size_t left) {
  size_t sent = 0;
  i2s_channel_write(tx, p, left, &sent, pdMS_TO_TICKS(1000));
}

static void play(const int16_t *src, size_t len, int volume) {
  static int16_t frame[256 * 2];
  for (size_t i = 0; i < len; i += 256) {
    size_t n = min((size_t)256, len - i);
    for (size_t k = 0; k < n; k++) frame[2 * k] = frame[2 * k + 1] = (int32_t)src[i + k] * volume / 100;
    writeAll((const uint8_t *)frame, n * 4);
  }
  memset(frame, 0, sizeof frame);
  for (int k = 0; k < 20; k++) writeAll((const uint8_t *)frame, sizeof frame);   // ~100 ms of silence to end cleanly
}

static void playerTask(void *) {
  Sound s;
  for (;;) {
    if (xQueueReceive(queue, &s, portMAX_DELAY) != pdTRUE) continue;
    bool muted; int vol;
    { StateLock l; muted = settings.muted; vol = settings.volume; }
    if ((muted && s != SOUND_PREVIEW) || vol == 0) continue;
    if ((s == SOUND_CHIME || s == SOUND_PREVIEW) && chime) play(chime, chimeLen, vol);
    if (s == SOUND_MISS && miss) play(miss, missLen, vol);
  }
}

void soundBegin() {
  static const int chimeHz[] = {523, 659, 784};          // C5 E5 G5, the proven chime
  static const int missHz[]  = {392, 330};               // a soft falling "oh well" for a 0-bean roll
  chime = render(chimeHz, 3, 9600, 12000, CHIME_PEAK_FULL, chimeLen);       // 0.7 s, 67 KB
  miss  = render(missHz, 2, 4800, 6000, CHIME_PEAK_FULL * 6 / 10, missLen); // 0.22 s, 21 KB
  if (!chime || !miss) logf("sound: not enough memory for the buffers\n");
  i2s_chan_config_t cc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  cc.dma_desc_num = 6;
  cc.dma_frame_num = 240;
  cc.auto_clear = true;
  i2s_std_config_t sc = {
    .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(AUDIO_RATE),
    .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
    .gpio_cfg = { .mclk = I2S_GPIO_UNUSED, .bclk = (gpio_num_t)PIN_I2S_BCLK, .ws = (gpio_num_t)PIN_I2S_LRC,
                  .dout = (gpio_num_t)PIN_I2S_DIN, .din = I2S_GPIO_UNUSED, .invert_flags = {} },
  };
  if (i2s_new_channel(&cc, &tx, nullptr) != ESP_OK || i2s_channel_init_std_mode(tx, &sc) != ESP_OK ||
      i2s_channel_enable(tx) != ESP_OK) {
    logf("sound: I2S init failed\n");
    return;
  }
  queue = xQueueCreate(4, sizeof(Sound));
  xTaskCreate(playerTask, "sound", 4096, nullptr, 3, nullptr);
  ok = chime && miss;
}

void soundPlay(Sound s) {
  if (queue) xQueueSend(queue, &s, 0);
}

bool soundOk() { return ok; }
