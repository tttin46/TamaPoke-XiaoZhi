#include "xz_sprites.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#ifdef ESP_PLATFORM
#include <Arduino.h>
#include "esp_partition.h"
#include "miniz.h"   // tinfl trong ROM của ESP32-S3
static const esp_partition_t *s_part = nullptr;
static bool rd(uint32_t off, void *dst, size_t n) {
  return esp_partition_read(s_part, off, dst, n) == ESP_OK;
}
static void *bigAlloc(size_t n) { return ps_malloc(n); }
#else
// emulator: đọc file sprites.bin (biến môi trường XZ_SPRITES, mặc định ./sprites.bin)
#include <zlib.h>
static FILE *s_f = nullptr;
static bool rd(uint32_t off, void *dst, size_t n) {
  return s_f && fseek(s_f, off, SEEK_SET) == 0 && fread(dst, 1, n, s_f) == n;
}
static void *bigAlloc(size_t n) { return malloc(n); }
#endif

struct Ent { uint16_t key, flags; uint32_t off, clen, ulen; };
static Ent *s_ents = nullptr;
static uint16_t s_n = 0, s_mons = 0;

bool xzSprBegin() {
  if (s_ents) return true;
#ifdef ESP_PLATFORM
  s_part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, (esp_partition_subtype_t)0x40, "sprites");
  if (!s_part) { printf("sprites: không có phân vùng\n"); return false; }
#else
  const char *path = getenv("XZ_SPRITES");
  s_f = fopen(path ? path : "sprites.bin", "rb");
  if (!s_f) return false;
#endif
  uint8_t h[8];
  if (!rd(0, h, 8) || memcmp(h, "XZSP", 4) != 0) {
    printf("sprites: phân vùng chưa có ảnh sprite (nạp lại bản full .bin)\n");
    return false;
  }
  uint16_t n;
  memcpy(&n, h + 6, 2);
  Ent *e = (Ent *)bigAlloc((size_t)n * sizeof(Ent));
  if (!e || !rd(8, e, (size_t)n * sizeof(Ent))) { free(e); return false; }
  s_ents = e;
  s_n = n;
  for (uint16_t i = 0; i < n; i++)
    if (e[i].key < XZSPR_SHINY) s_mons++;
  printf("sprites: %u Pokémon trong flash (%u mục)\n", s_mons, n);
  return true;
}

bool xzSprReady() { return s_ents != nullptr; }
uint16_t xzSprCount() { return s_mons; }

static const Ent *find(uint16_t key) {
  int lo = 0, hi = (int)s_n - 1;
  while (lo <= hi) {
    int m = (lo + hi) / 2;
    if (s_ents[m].key == key) return &s_ents[m];
    if (s_ents[m].key < key) lo = m + 1; else hi = m - 1;
  }
  return nullptr;
}

bool xzSprHas(uint16_t key) { return s_ents && find(key) != nullptr; }

uint8_t *xzSprLoad(uint16_t key, uint32_t *size) {
  const Ent *e = s_ents ? find(key) : nullptr;
  if (!e) return nullptr;
  uint8_t *c = (uint8_t *)malloc(e->clen);
  if (!c) c = (uint8_t *)bigAlloc(e->clen);
  uint8_t *u = (uint8_t *)bigAlloc(e->ulen);
  bool ok = c && u && rd(e->off, c, e->clen);
  if (ok) {
#ifdef ESP_PLATFORM
    tinfl_decompressor *d = (tinfl_decompressor *)malloc(sizeof(tinfl_decompressor));
    ok = d != nullptr;
    if (ok) {
      tinfl_init(d);
      size_t inLen = e->clen, outLen = e->ulen;
      tinfl_status st = tinfl_decompress(d, c, &inLen, u, u, &outLen,
          TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
      ok = st == TINFL_STATUS_DONE && outLen == e->ulen;
      free(d);
    }
#else
    uLongf outLen = e->ulen;
    ok = uncompress(u, &outLen, c, e->clen) == Z_OK && outLen == e->ulen;
#endif
  }
  free(c);
  if (!ok) { free(u); printf("sprites: lỗi giải nén mục %u\n", key); return nullptr; }
  if (size) *size = e->ulen;
  return u;
}
