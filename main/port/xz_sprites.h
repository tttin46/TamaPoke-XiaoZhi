// Sprite Pokémon nằm trong phân vùng flash "sprites" (ảnh XZSP do
// tools/mksprites.py tạo lúc build theo lựa chọn trong menuconfig).
// Thay cho thư mục /mons trên thẻ SD của bản gốc.
#pragma once
#include <stdint.h>
#include <stddef.h>

#define XZSPR_SHINY 0x8000
#define XZSPR_THUMBS 0xFFFF

bool xzSprBegin();                       // đọc mục lục; false nếu chưa nạp ảnh sprite
bool xzSprReady();
bool xzSprHas(uint16_t key);             // key = dex, dex|XZSPR_SHINY, XZSPR_THUMBS
uint16_t xzSprCount();                   // số Pokémon (không tính shiny/thumbs)
// giải nén vào PSRAM (caller free()); nullptr nếu không có / lỗi
uint8_t *xzSprLoad(uint16_t key, uint32_t *size);
