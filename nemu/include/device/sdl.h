#ifndef __DEVICE_SDL_H__
#define __DEVICE_SDL_H__

#include <SDL2/SDL.h>

void init_sdl_backend(void);

SDL_Window *sdl_ensure_window(
    int width,
    int height,
    const char *title
);

#endif