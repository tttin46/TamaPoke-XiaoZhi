// Stub SDL tối thiểu: emulator này chỉ dùng chế độ chụp màn hình (--shot),
// không mở cửa sổ. Đủ để main_sdl.cpp biên dịch khi máy không có SDL2.
#pragma once
#include <stdint.h>
typedef struct SDL_Window SDL_Window;
typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Texture SDL_Texture;
typedef struct { int32_t sym; } SDL_Keysym;
typedef struct { SDL_Keysym keysym; } SDL_KeyboardEvent;
typedef struct { int32_t x, y; } SDL_MouseButtonEvent;
typedef struct { int32_t x, y; } SDL_MouseMotionEvent;
typedef union { uint32_t type; struct { uint32_t type_; SDL_KeyboardEvent k; }; SDL_KeyboardEvent key; SDL_MouseButtonEvent button; SDL_MouseMotionEvent motion; } SDL_Event;
enum { SDL_QUIT = 1, SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP, SDL_MOUSEMOTION, SDL_KEYDOWN };
enum { SDLK_ESCAPE = 27 };
#define SDL_INIT_VIDEO 0
#define SDL_WINDOWPOS_CENTERED 0
#define SDL_WINDOW_ALLOW_HIGHDPI 0
#define SDL_RENDERER_ACCELERATED 0
#define SDL_RENDERER_PRESENTVSYNC 0
#define SDL_PIXELFORMAT_RGB888 0
#define SDL_TEXTUREACCESS_STREAMING 0
static inline int SDL_Init(int) { return -1; }
static inline const char *SDL_GetError() { return "no SDL in this build (use --shot)"; }
static inline SDL_Window *SDL_CreateWindow(const char *, int, int, int, int, int) { return 0; }
static inline SDL_Renderer *SDL_CreateRenderer(SDL_Window *, int, int) { return 0; }
static inline SDL_Texture *SDL_CreateTexture(SDL_Renderer *, int, int, int, int) { return 0; }
static inline int SDL_PollEvent(SDL_Event *) { return 0; }
static inline int SDL_UpdateTexture(SDL_Texture *, const void *, const void *, int) { return 0; }
static inline int SDL_RenderCopy(SDL_Renderer *, SDL_Texture *, const void *, const void *) { return 0; }
static inline void SDL_RenderPresent(SDL_Renderer *) {}
static inline void SDL_Delay(uint32_t) {}
static inline void SDL_DestroyTexture(SDL_Texture *) {}
static inline void SDL_DestroyRenderer(SDL_Renderer *) {}
static inline void SDL_DestroyWindow(SDL_Window *) {}
static inline void SDL_Quit() {}
