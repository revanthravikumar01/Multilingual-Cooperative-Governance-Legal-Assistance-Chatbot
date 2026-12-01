#include "mic.h"

#include "config.h"
#include "driver/i2s_std.h"

namespace mic {
namespace {

i2s_chan_handle_t g_rx = nullptr;
int32_t g_raw[kBlock * 2];  // stereo slots; the INMP441 fills one side (L/R pin -> GND = left)
int g_slot = -1;            // which side carries the sound, detected on the first read
float g_dc = 0.0f;          // slowly tracked constant offset (measured -400 .. -760)
bool g_dc_known = false;

// 24-bit audio in 32-bit slots -> 16-bit. Tested 2026-12-01: 14 clipped normal speech at ~25 cm,
// so 16 (12 dB quieter) leaves headroom.
constexpr int kShift = 16;

}  // namespace

bool begin() {
  i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  if (i2s_new_channel(&chan_cfg, nullptr, &g_rx) != ESP_OK) return false;
  i2s_std_config_t cfg = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(kRate),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
      .gpio_cfg = {
          .mclk = I2S_GPIO_UNUSED,
          .bclk = (gpio_num_t)PIN_MIC_SCK,
          .ws = (gpio_num_t)PIN_MIC_WS,
          .dout = I2S_GPIO_UNUSED,
          .din = (gpio_num_t)PIN_MIC_SD,
          .invert_flags = {.mclk_inv = false, .bclk_inv = false, .ws_inv = false},
      },
  };
  if (i2s_channel_init_std_mode(g_rx, &cfg) != ESP_OK) return false;
  return i2s_channel_enable(g_rx) == ESP_OK;
}

void start() {
  int16_t scratch[kBlock];
  g_dc_known = false;
  read(scratch);  // drop the first block (start-up noise; also detects the side and offset)
}

int read(int16_t* out) {
  size_t bytes = 0;
  if (g_rx == nullptr || i2s_channel_read(g_rx, g_raw, sizeof(g_raw), &bytes, 200) != ESP_OK) return 0;
  int frames = bytes / (2 * sizeof(int32_t));
  if (frames == 0) return 0;
  if (g_slot < 0) {
    double energy[2] = {0, 0};
    for (int i = 0; i < frames; i++) {
      for (int s = 0; s < 2; s++) {
        double v = (double)(g_raw[2 * i + s] >> kShift);
        energy[s] += v * v;
      }
    }
    g_slot = energy[1] > energy[0] ? 1 : 0;
    Serial.printf("Microphone data on the %s side\n", g_slot ? "right" : "left");
  }
  if (!g_dc_known) {
    // Start from this block's average so the first words aren't shifted.
    double sum = 0;
    for (int i = 0; i < frames; i++) sum += (g_raw[2 * i + g_slot] >> kShift);
    g_dc = (float)(sum / frames);
    g_dc_known = true;
  }
  for (int i = 0; i < frames; i++) {
    float v = (float)(g_raw[2 * i + g_slot] >> kShift);
    g_dc += 0.0003f * (v - g_dc);  // follows the offset over ~0.2 s, not the speech
    out[i] = (int16_t)constrain((int32_t)(v - g_dc), -32768, 32767);
  }
  return frames;
}

}  // namespace mic
