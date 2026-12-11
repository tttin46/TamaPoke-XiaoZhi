// Emulator: "màn" chỉ là framebuffer 296x240 của canvas; main_sdl ghi ra PPM.
#include "xz_display.h"
#include <stdlib.h>
static int vx, vy, vw = 296, vh = 240;
bool xzDisplayBegin() { return true; }
void xzDisplayPresent(const uint16_t *, int, int) {}
void xzDisplaySetViewport(int x, int y, int w, int h) { vx = x; vy = y; vw = w; vh = h; }
void xzDisplayViewport(int *x, int *y, int *w, int *h) { *x = vx; *y = vy; *w = vw; *h = vh; }
void xzBacklight(uint8_t) {}
void *xzAllocFrame(size_t n) { return calloc(1, n); }
