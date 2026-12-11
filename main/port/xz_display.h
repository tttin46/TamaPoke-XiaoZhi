#pragma once
#include <stdint.h>
#include <stddef.h>

// Màn NV3030B/NV3023 296x240 của board Xiaozhi 3st (SPI3, DMA).
bool xzDisplayBegin();
// Đẩy framebuffer 296x240 (RGB565) ra màn.
void xzDisplayPresent(const uint16_t *fb, int w, int h);
// Vùng trên màn thật ứng với khung logic 466x466 của game (canvas đặt, cảm
// ứng dùng để ánh xạ ngược toạ độ chạm).
void xzDisplaySetViewport(int x, int y, int w, int h);
void xzDisplayViewport(int *x, int *y, int *w, int *h);
// Cấp framebuffer (PSRAM trên board).
void *xzAllocFrame(size_t bytes);
// Đèn nền PWM 0..255 (0 = tắt).
void xzBacklight(uint8_t level);
