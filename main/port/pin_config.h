#pragma once

// Chân cắm của board OSTB Xiaozhi 3st (D-Solution 2.0" 2-Mic), ESP32-S3 N16R8.
// Nguồn: ostb-xiaozhi-3st/config.h và PINOUT.md của firmware Xiaozhi.
// Tên macro giữ giống pin_config.h gốc của TamaPoke để code game không phải đổi.

// ---- Màn hình NV3030B / NV3023, SPI, 296x240 (sau khi xoay ngang) ----
#define LCD_SCLK 9
#define LCD_MOSI 10
#define LCD_DC 8
#define LCD_CS 14
#define LCD_RESET 18
#define LCD_BL 13
#define LCD_PANEL_W 296          // kích thước vật lý sau swap XY
#define LCD_PANEL_H 240
#define LCD_GAP_X 24
#define LCD_GAP_Y 0

// Kích thước canvas LOGIC mà code game vẽ lên (466x466 như bản gốc). Canvas
// (port/Arduino_GFX_Library.h) đổi từng lệnh vẽ sang màn thật 296x240.
#define LCD_WIDTH 466
#define LCD_HEIGHT 466

// Game đã được bố trí lại cho màn chữ nhật (các khối #if XZ_RECT trong
// TamaPoke.ino). Trong hệ logic, màn thật trải từ x = SCR_L tới SCR_R.
#define XZ_RECT 1
#define SCR_L (-54)
#define SCR_R 520
// màn phụ: giãn ngang 22/16 = 1.375 lần quanh tâm, chữ 24/16 = 1.5 lần
#define XZ_OV_W16 22
#define XZ_OV_T16 24

// sprite Pokémon đọc từ phân vùng flash "sprites" thay cho thẻ SD
#define XZ_FLASH_SPRITES 1

// ---- I2C dùng chung: cảm ứng CST816S + codec ES8311 + ES7210 ----
#define IIC_SDA 12
#define IIC_SCL 11
#define TP_INT -1                // board không nối chân INT của cảm ứng
#define TP_RESET -1

// ---- Âm thanh ES8311 (loa) + ES7210 (mic, không dùng) ----
#define I2S_MCK_IO 5
#define I2S_BCK_IO 15
#define I2S_WS_IO 16
#define I2S_DO_IO 6
#define I2S_DI_IO 7
#define PA 4                     // NS4150, mức cao = bật

// ---- Nguồn và nút ----
#define BAT_ADC_PIN 17           // ADC2_CH6, qua cầu chia áp
#define CHG_PIN 47               // mức thấp = đang sạc
#define BTN_BOOT 0               // thay cho nút PWR của AXP2101
#define BTN_VOL_UP 40
#define BTN_VOL_DOWN 39
#define LED_PIN 48

// ---- Không có khe thẻ nhớ trên board này ----
#define SDMMC_CLK -1
#define SDMMC_CMD -1
#define SDMMC_DATA -1
#define SDMMC_CS -1
