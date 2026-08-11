#include <am.h>
#include <nemu.h>
#include <string.h>

#define AUDIO_FREQ_ADDR      (AUDIO_ADDR + 0x00)
#define AUDIO_CHANNELS_ADDR  (AUDIO_ADDR + 0x04)
#define AUDIO_SAMPLES_ADDR   (AUDIO_ADDR + 0x08)
#define AUDIO_SBUF_SIZE_ADDR (AUDIO_ADDR + 0x0c)
#define AUDIO_INIT_ADDR      (AUDIO_ADDR + 0x10)
#define AUDIO_COUNT_ADDR     (AUDIO_ADDR + 0x14)

void __am_audio_init() {
}

void __am_audio_config(AM_AUDIO_CONFIG_T *cfg) {
  cfg->present = true;
  cfg->bufsize = inl(AUDIO_SBUF_SIZE_ADDR);
}

void __am_audio_ctrl(AM_AUDIO_CTRL_T *ctrl) {
  outl(AUDIO_FREQ_ADDR, ctrl->freq);
  outl(AUDIO_CHANNELS_ADDR, ctrl->channels);
  outl(AUDIO_SAMPLES_ADDR, ctrl->samples);
  outl(AUDIO_INIT_ADDR, 1);
}

void __am_audio_status(AM_AUDIO_STATUS_T *stat) {
  stat->count = 0;
  stat->count = inl(AUDIO_COUNT_ADDR);
}

void __am_audio_play(AM_AUDIO_PLAY_T *ctl) {
  static uint32_t wpos = 0;
  uint8_t *src = (uint8_t *)ctl->buf.start;
  int len = (uint8_t *)ctl->buf.end - (uint8_t *)ctl->buf.start;
  int sbuf_size = inl(AUDIO_SBUF_SIZE_ADDR);

  while (len > 0) {
    int count = inl(AUDIO_COUNT_ADDR);
    int free_space = sbuf_size - count;
    if (free_space <= 0) {
      continue;
    }
    int chunk = (len < free_space) ? len : free_space;
    int till_end = sbuf_size - wpos;
    int n1 = (chunk < till_end) ? chunk : till_end;
    memcpy((void *)(uintptr_t)(AUDIO_SBUF_ADDR + wpos), src, n1);
    if (chunk > n1) {
      memcpy((void *)(uintptr_t)AUDIO_SBUF_ADDR, src + n1, chunk - n1);
    }
    wpos = (wpos + chunk) % sbuf_size;
    src += chunk;
    len -= chunk;
  }
}