/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <common.h>
#include <device/map.h>
#include <SDL2/SDL.h>

enum {
  reg_freq,
  reg_channels,
  reg_samples,
  reg_sbuf_size,
  reg_init,
  reg_count,
  nr_reg
};

static uint8_t *sbuf = NULL;
static uint32_t *audio_base = NULL;
static uint32_t sbuf_size = 0;
static uint32_t sbuf_count = 0;
static uint32_t sbuf_rpos = 0;
static uint32_t sbuf_wpos = 0;
static SDL_mutex *audio_mutex = NULL;

static void audio_lock() {
  if (audio_mutex) {
    SDL_LockMutex(audio_mutex);
  }
}

static void audio_unlock() {
  if (audio_mutex) {
    SDL_UnlockMutex(audio_mutex);
  }
}

static void audio_play(void *userdata, uint8_t *stream, int len) {
  if (sbuf_size == 0) {
    memset(stream, 0, len);
    return;
  }
  int nread = 0;
  audio_lock();
  if (sbuf_count < (uint32_t)len) {
    nread = sbuf_count;
  } else {
    nread = len;
  }

  for (int i = 0; i < nread; i++) {
    stream[i] = sbuf[sbuf_rpos];
    sbuf_rpos = (sbuf_rpos + 1) % sbuf_size;
  }
  sbuf_count -= nread;
  audio_base[reg_count] = sbuf_count;
  audio_unlock();

  if (nread < len) {
    memset(stream + nread, 0, len - nread);
  }
}

static void audio_init_sdl() {
  SDL_AudioSpec s = {};
  s.freq = audio_base[reg_freq];
  s.format = AUDIO_S16SYS;
  s.channels = audio_base[reg_channels];
  s.samples = audio_base[reg_samples];
  s.callback = audio_play;
  s.userdata = NULL;

  sbuf_count = 0;
  sbuf_rpos = 0;
  sbuf_wpos = 0;
  audio_base[reg_count] = 0;

  if (audio_mutex == NULL) {
    audio_mutex = SDL_CreateMutex();
  }

  if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {
    SDL_OpenAudio(&s, NULL);
    SDL_PauseAudio(0);
  }
}

static void audio_io_handler(uint32_t offset, int len, bool is_write) {
  if (!is_write) {
    return;
  }

  uint32_t reg = offset / sizeof(uint32_t);
  if (reg == reg_init) {
    audio_init_sdl();
  }
}

static void audio_sbuf_io_handler(uint32_t offset, int len, bool is_write) {
  if (!is_write) {
    return;
  }

  audio_lock();
  if (sbuf_size == 0) {
    audio_unlock();
    return;
  }

  sbuf_wpos = (offset + len) % sbuf_size;
  if (sbuf_count + (uint32_t)len > sbuf_size) {
    sbuf_count = sbuf_size;
  } else {
    sbuf_count += len;
  }
  audio_base[reg_count] = sbuf_count;
  audio_unlock();
}

void init_audio() {
  uint32_t space_size = sizeof(uint32_t) * nr_reg;
  audio_base = (uint32_t *)new_space(space_size);
  audio_base[reg_freq] = 0;
  audio_base[reg_channels] = 0;
  audio_base[reg_samples] = 0;
  audio_base[reg_sbuf_size] = CONFIG_SB_SIZE;
  audio_base[reg_init] = 0;
  audio_base[reg_count] = 0;
#ifdef CONFIG_HAS_PORT_IO
  add_pio_map ("audio", CONFIG_AUDIO_CTL_PORT, audio_base, space_size, audio_io_handler);
#else
  add_mmio_map("audio", CONFIG_AUDIO_CTL_MMIO, audio_base, space_size, audio_io_handler);
#endif

  sbuf_size = CONFIG_SB_SIZE;
  sbuf = (uint8_t *)new_space(sbuf_size);
  add_mmio_map("audio-sbuf", CONFIG_SB_ADDR, sbuf, sbuf_size, audio_sbuf_io_handler);
}
