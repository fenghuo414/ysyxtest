#include <am.h>
#include <klib-macros.h>
#include <riscv/riscv.h>
#include <stdint.h>
#define VGA_FB_BASE  0x21000000u
#define VGA_WIDTH    640
#define VGA_HEIGHT   480

 void __am_gpu_config(AM_GPU_CONFIG_T *cfg) {
  cfg->present = true;
  cfg->has_accel = false;
  cfg->width = VGA_WIDTH;
  cfg->height = VGA_HEIGHT;
  cfg->vmemsz = VGA_WIDTH * VGA_HEIGHT * 4;
}


void __am_gpu_status(AM_GPU_STATUS_T *status) {
  status->ready = true;
}

void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl) {
  const uint32_t *pixels = (const uint32_t *)ctl->pixels;

  if (pixels == NULL || ctl->w <= 0 || ctl->h <= 0) {
    return;
  }

  for (int row = 0; row < ctl->h; row++) {
    int screen_y = ctl->y + row;

    if (screen_y < 0 || screen_y >= VGA_HEIGHT) {
      continue;
    }

    for (int col = 0; col < ctl->w; col++) {
      int screen_x = ctl->x + col;
      if (screen_x < 0 || screen_x >= VGA_WIDTH) {
        continue;
      }
      uint32_t color = pixels[row * ctl->w + col];
      uintptr_t addr =VGA_FB_BASE + ((uintptr_t)screen_y * VGA_WIDTH+ (uintptr_t)screen_x) * 4u;
      outl(addr, color);
    }
  }
}