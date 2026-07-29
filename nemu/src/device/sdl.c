#include <common.h>
#include <device/sdl.h>

static SDL_Window *window = NULL;

void init_sdl_backend(void) {
  uint32_t flags = SDL_INIT_VIDEO | SDL_INIT_EVENTS;

  if ((SDL_WasInit(flags) & flags) == flags) {
    return;
  }

  int ret = SDL_Init(flags);
  Assert(ret == 0, "SDL_Init failed: %s", SDL_GetError());
}

SDL_Window *sdl_ensure_window(
    int width,
    int height,
    const char *title
) {
  init_sdl_backend();

  if (window == NULL) {
    window = SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width,
        height,
        SDL_WINDOW_SHOWN
    );

    Assert(
        window != NULL,
        "SDL_CreateWindow failed: %s",
        SDL_GetError()
    );
  } else {
    SDL_SetWindowSize(window, width, height);
    SDL_SetWindowTitle(window, title);
  }

  return window;
}