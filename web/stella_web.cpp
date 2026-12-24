// Stella's libretro core behind a few plain functions for JavaScript.
// Copyright 2026 olaugh. Free software under the GNU General Public License, version 2 or later, like Stella.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include "libretro.h"

static uint32_t pixels[1024 * 512];
static unsigned width, height, held;

static bool environment(unsigned cmd, void* data) {
  return cmd == RETRO_ENVIRONMENT_SET_PIXEL_FORMAT && *static_cast<retro_pixel_format*>(data) == RETRO_PIXEL_FORMAT_XRGB8888;
}
static void video(const void* data, unsigned w, unsigned h, size_t pitch) {
  if (!data || size_t(w) * h > sizeof pixels / 4) return;
  width = w; height = h;
  for (unsigned y = 0; y < h; y++) {
    const uint32_t* row = reinterpret_cast<const uint32_t*>(static_cast<const char*>(data) + y * pitch);
    for (unsigned x = 0; x < w; x++) {
      const uint32_t v = row[x];  // XRGB to the canvas's ABGR
      pixels[y * w + x] = 0xff000000u | (v & 0xff00) | (v >> 16 & 0xff) | (v & 0xff) << 16;
    }
  }
}
static void sample(int16_t, int16_t) {}
static size_t samples(const int16_t*, size_t n) { return n; }
static void poll() {}
static int16_t input(unsigned port, unsigned, unsigned, unsigned id) { return port == 0 && id < 16 ? held >> id & 1 : 0; }

extern "C" {
int web_load(const uint8_t* rom, size_t size) {
  retro_set_environment(environment);
  retro_set_video_refresh(video);
  retro_set_audio_sample(sample);
  retro_set_audio_sample_batch(samples);
  retro_set_input_poll(poll);
  retro_set_input_state(input);
  retro_init();
  retro_game_info game = {"chess.df", rom, size, nullptr};
  try { return retro_load_game(&game); } catch (const std::exception& e) { std::puts(e.what()); return 0; }
}
// one frame, with these buttons held: bit n is the libretro joypad's button n
void web_frame(unsigned buttons) { held = buttons; retro_run(); }
void web_power() { retro_reset(); }
uint32_t* web_pixels() { return pixels; }
unsigned web_width() { return width; }
unsigned web_height() { return height; }
uint8_t* web_ram() { return static_cast<uint8_t*>(retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM)); }
}
