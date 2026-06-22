#include <am.h>
#include <klib.h>
#include <nemu.h>

#define SYNC_ADDR (VGACTL_ADDR + 4)

static inline int screen_width() {
  uint32_t cfg = inl(VGACTL_ADDR);
  return cfg >> 16;
}

static inline int screen_height() {
  uint32_t cfg = inl(VGACTL_ADDR);
  return cfg & 0xffff;
}

void __am_gpu_init() {
  int i;
  int w = screen_width();   // 用你已经实现的函数
  int h = screen_height();
  uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;
  for (i = 0; i < w * h; i ++) fb[i] = i;
  outl(SYNC_ADDR, 1);
}

void __am_gpu_config(AM_GPU_CONFIG_T *cfg) {
  int w = screen_width();
  int h = screen_height();
  *cfg = (AM_GPU_CONFIG_T) {
    .present = true, .has_accel = false,
    .width = w, .height = h,
    .vmemsz = w * h * sizeof(uint32_t)
  };
}

void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl) {
  if (ctl->pixels) {
    int w = screen_width();
    int h = screen_height();
    if (ctl->x < w && ctl->y < h) {
      int draw_w = ctl->w;
      int draw_h = ctl->h;
      if (ctl->x + draw_w > w) draw_w = w - ctl->x;
      if (ctl->y + draw_h > h) draw_h = h - ctl->y;

      uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;
      const uint32_t *src = (const uint32_t *)ctl->pixels;
      for (int j = 0; j < draw_h; j++) {
        memcpy(&fb[(ctl->y + j) * w + ctl->x],
               &src[j * ctl->w],
               draw_w * sizeof(uint32_t));
      }
    }
  }
  if (ctl->sync) {
    outl(SYNC_ADDR, 1);
  }
}

void __am_gpu_status(AM_GPU_STATUS_T *status) {
  status->ready = true;
}
