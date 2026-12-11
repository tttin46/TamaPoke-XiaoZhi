// Driver màn hình cho board Xiaozhi 3st.
//
// Không dùng component esp_lcd_nv3023 ngoài: chỉ cần panel IO SPI có sẵn trong
// ESP-IDF, gửi đúng chuỗi lệnh khởi tạo mà firmware Xiaozhi dùng
// (ostb-xiaozhi-3st.cc), rồi CASET/RASET/RAMWR theo từng dải.
//
// Hướng màn: chuỗi init kết thúc với MADCTL=0xA8; Xiaozhi sau đó bật swap_xy và
// mirror X/Y, tức MADCTL cuối = MY|MX|MV|BGR = 0xE8, cùng gap X = 24.

#include "xz_display.h"
#include "pin_config.h"
#include "sdkconfig.h"
#include <Arduino.h>
#include <driver/spi_master.h>
#include <esp_lcd_panel_io.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#ifndef CONFIG_XZ_LCD_SPI_MHZ
#define CONFIG_XZ_LCD_SPI_MHZ 80
#endif
#ifndef CONFIG_XZ_LCD_MADCTL
#define CONFIG_XZ_LCD_MADCTL 0xE8
#endif

#define STRIP_ROWS 20
#define STRIP_PIX (LCD_PANEL_W * STRIP_ROWS)

struct InitCmd { uint8_t cmd; uint8_t len; uint8_t data[8]; uint16_t delayMs; };
static const InitCmd kInit[] = {
  {0xFD, 2, {0x06, 0x08}, 0},
  {0x61, 2, {0x07, 0x04}, 0},
  {0x62, 3, {0x00, 0x44, 0x45}, 0},
  {0x63, 4, {0x41, 0x07, 0x12, 0x12}, 0},
  {0x64, 1, {0x37}, 0},
  {0x65, 3, {0x09, 0x10, 0x21}, 0},
  {0x66, 3, {0x09, 0x10, 0x21}, 0},
  {0x67, 2, {0x20, 0x40}, 0},
  {0x68, 4, {0x90, 0x4C, 0x7C, 0x66}, 0},
  {0xB1, 3, {0x0F, 0x02, 0x01}, 0},
  {0xB4, 1, {0x01}, 0},
  {0xB5, 4, {0x02, 0x02, 0x0A, 0x14}, 0},
  {0xB6, 5, {0x04, 0x01, 0x9F, 0x00, 0x02}, 0},
  {0xDF, 1, {0x11}, 0},
  {0xE2, 6, {0x13, 0x00, 0x00, 0x30, 0x33, 0x3F}, 0},
  {0xE5, 6, {0x3F, 0x33, 0x30, 0x00, 0x00, 0x13}, 0},
  {0xE1, 2, {0x00, 0x57}, 0},
  {0xE4, 2, {0x58, 0x00}, 0},
  {0xE0, 8, {0x01, 0x03, 0x0D, 0x0E, 0x0E, 0x0C, 0x15, 0x19}, 0},
  {0xE3, 8, {0x1A, 0x16, 0x0C, 0x0F, 0x0E, 0x0D, 0x02, 0x01}, 0},
  {0xE6, 2, {0x00, 0xFF}, 0},
  {0xE7, 6, {0x01, 0x04, 0x03, 0x03, 0x00, 0x12}, 0},
  {0xE8, 3, {0x00, 0x70, 0x00}, 0},
  {0xEC, 1, {0x52}, 0},
  {0xF1, 3, {0x01, 0x01, 0x02}, 0},
  {0xF6, 4, {0x09, 0x10, 0x00, 0x00}, 0},
  {0xFD, 2, {0xFA, 0xFC}, 0},
  {0x3A, 1, {0x05}, 0},          // RGB565
  {0x35, 1, {0x00}, 0},
  {0x36, 1, {CONFIG_XZ_LCD_MADCTL}, 0},
  {0x20, 0, {0}, 0},             // không đảo màu
  {0x11, 0, {0}, 200},           // thoát sleep
  {0x29, 0, {0}, 10},            // bật hiển thị
};

static esp_lcd_panel_io_handle_t gIo = nullptr;
static uint16_t *gStrip[2] = {nullptr, nullptr};
static SemaphoreHandle_t gFree = nullptr;   // số dải đang rảnh (0..2)
static bool gReady = false;
static int gVx = 0, gVy = 0, gVw = LCD_PANEL_W, gVh = LCD_PANEL_H;

static bool IRAM_ATTR onDone(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *, void *) {
  BaseType_t woke = pdFALSE;
  xSemaphoreGiveFromISR(gFree, &woke);
  return woke == pdTRUE;
}

static void blInit() {
  ledcAttach(LCD_BL, 20000, 8);
  ledcWrite(LCD_BL, 0);
}

void xzBacklight(uint8_t level) {
  static bool init = false;
  if (!init) { blInit(); init = true; }
  ledcWrite(LCD_BL, level);
}

bool xzDisplayBegin() {
  if (gReady) return true;
  spi_bus_config_t bus = {};
  bus.mosi_io_num = LCD_MOSI;
  bus.miso_io_num = -1;
  bus.sclk_io_num = LCD_SCLK;
  bus.quadwp_io_num = -1;
  bus.quadhd_io_num = -1;
  bus.max_transfer_sz = STRIP_PIX * 2;
  if (spi_bus_initialize(SPI3_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK) {
    Serial.println("LCD: spi_bus_initialize fail");
    return false;
  }

  gFree = xSemaphoreCreateCounting(2, 2);
  esp_lcd_panel_io_spi_config_t io = {};
  io.cs_gpio_num = LCD_CS;
  io.dc_gpio_num = LCD_DC;
  io.spi_mode = 0;
  io.pclk_hz = CONFIG_XZ_LCD_SPI_MHZ * 1000 * 1000;
  io.trans_queue_depth = 4;
  io.on_color_trans_done = onDone;
  io.lcd_cmd_bits = 8;
  io.lcd_param_bits = 8;
  if (esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI3_HOST, &io, &gIo) != ESP_OK) {
    Serial.println("LCD: panel io fail");
    return false;
  }

  // reset cứng
  pinMode(LCD_RESET, OUTPUT);
  digitalWrite(LCD_RESET, HIGH); delay(10);
  digitalWrite(LCD_RESET, LOW);  delay(20);
  digitalWrite(LCD_RESET, HIGH); delay(120);

  for (const InitCmd &c : kInit) {
    esp_lcd_panel_io_tx_param(gIo, c.cmd, c.len ? c.data : nullptr, c.len);
    if (c.delayMs) delay(c.delayMs);
  }

  for (int i = 0; i < 2; i++) {
    gStrip[i] = (uint16_t *)heap_caps_malloc(STRIP_PIX * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!gStrip[i]) { Serial.println("LCD: no DMA RAM"); return false; }
  }
  gReady = true;

  // xoá màn về đen trước khi bật đèn nền
  for (int y = 0; y < LCD_PANEL_H; y += STRIP_ROWS) {
    xSemaphoreTake(gFree, portMAX_DELAY);
    uint16_t *s = gStrip[(y / STRIP_ROWS) & 1];
    memset(s, 0, STRIP_PIX * 2);
    int rows = min(STRIP_ROWS, LCD_PANEL_H - y);
    uint8_t ca[4] = {(uint8_t)(LCD_GAP_X >> 8), (uint8_t)LCD_GAP_X,
                     (uint8_t)((LCD_GAP_X + LCD_PANEL_W - 1) >> 8), (uint8_t)(LCD_GAP_X + LCD_PANEL_W - 1)};
    int y0 = y + LCD_GAP_Y, y1 = y0 + rows - 1;
    uint8_t ra[4] = {(uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1};
    esp_lcd_panel_io_tx_param(gIo, 0x2A, ca, 4);
    esp_lcd_panel_io_tx_param(gIo, 0x2B, ra, 4);
    esp_lcd_panel_io_tx_color(gIo, 0x2C, s, LCD_PANEL_W * rows * 2);
  }
  return true;
}

void xzDisplaySetViewport(int x, int y, int w, int h) { gVx = x; gVy = y; gVw = w; gVh = h; }

void xzDisplayViewport(int *x, int *y, int *w, int *h) {
  *x = gVx; *y = gVy; *w = gVw; *h = gVh;
}

void *xzAllocFrame(size_t bytes) { return heap_caps_calloc(1, bytes, MALLOC_CAP_SPIRAM); }

void xzDisplayPresent(const uint16_t *fb, int w, int h) {
  if (!gReady || !fb || w != LCD_PANEL_W || h != LCD_PANEL_H) return;
  for (int y = 0; y < LCD_PANEL_H; y += STRIP_ROWS) {
    int rows = min(STRIP_ROWS, LCD_PANEL_H - y);
    xSemaphoreTake(gFree, portMAX_DELAY);
    uint16_t *s = gStrip[(y / STRIP_ROWS) & 1];
    const uint16_t *src = fb + y * LCD_PANEL_W;
    for (int i = 0; i < rows * LCD_PANEL_W; i++) { uint16_t c = src[i]; s[i] = (c >> 8) | (c << 8); }
    int x0 = LCD_GAP_X, x1 = LCD_GAP_X + LCD_PANEL_W - 1;
    int y0 = y + LCD_GAP_Y, y1 = y0 + rows - 1;
    uint8_t ca[4] = {(uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1};
    uint8_t ra[4] = {(uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1};
    esp_lcd_panel_io_tx_param(gIo, 0x2A, ca, 4);
    esp_lcd_panel_io_tx_param(gIo, 0x2B, ra, 4);
    esp_lcd_panel_io_tx_color(gIo, 0x2C, s, LCD_PANEL_W * rows * 2);
  }
}
