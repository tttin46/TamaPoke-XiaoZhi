// [xiaozhi] Sampled sounds. See xz_voice.h.
#include "xz_voice.h"
#include "xz_sprites.h"
#include <stdlib.h>
#include <string.h>

static const int8_t IDX_TAB[16] = { -1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8 };
static const int16_t STEP_TAB[89] = {
  7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
  50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230,
  253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
  1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327,
  3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442,
  11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };

bool xzSfxHas(uint8_t id) { return xzSprReady() && xzSprHas(XZS_KEY(id, 0)); }
bool xzCryHas(int16_t dex) { return dex > 0 && dex < 0x400 && xzSprReady() && xzSprHas(XZC_KEY(dex)); }

static uint32_t gRnd = 0x1234567u;

bool xzSfxClip(uint8_t id, XzPcmOut out) {
  if (!xzSprReady()) return false;
  uint8_t nvar = 0;
  while (nvar < 16 && xzSprHas(XZS_KEY(id, nvar))) nvar++;
  if (!nvar) return false;
  gRnd = gRnd * 1103515245u + 12345u;
  return xzClipPlay(XZS_KEY(id, (gRnd >> 16) % nvar), 100, out);
}

bool xzCryClip(int16_t dex, XzPcmOut out) {
  return xzCryHas(dex) && xzClipPlay(XZC_KEY(dex), 100, out);
}

bool xzClipPlay(uint16_t key, uint8_t rate100, XzPcmOut out) {
  if (!xzSprReady() || !xzSprHas(key)) return false;
  uint32_t size = 0;
  uint8_t *d = xzSprLoad(key, &size);
  if (!d) return false;
  // header: "XZV1" u16 rate u16 0 u32 n  i16 pred u8 idx u8 0  then nibbles
  if (size < 16 || memcmp(d, "XZV1", 4) != 0) { free(d); return false; }
  uint32_t n;
  uint16_t srate;
  memcpy(&srate, d + 4, 2);
  memcpy(&n, d + 8, 4);
  if (srate < 4000 || srate > 48000) srate = XZV_RATE;
  int32_t pred = (int16_t)(d[12] | (d[13] << 8));
  int idx = d[14] > 88 ? 88 : d[14];
  const uint8_t *nib = d + 16;
  if (n > (size - 16) * 2) n = (size - 16) * 2;
  if (n < 2) { free(d); return false; }

  int16_t *pcm = (int16_t *)malloc((size_t)n * 2);
  if (!pcm) { free(d); return false; }
  for (uint32_t i = 0; i < n; i++) {
    uint8_t c = (i & 1) ? (nib[i >> 1] >> 4) : (nib[i >> 1] & 0x0F);
    int step = STEP_TAB[idx];
    int diff = step >> 3;
    if (c & 4) diff += step;
    if (c & 2) diff += step >> 1;
    if (c & 1) diff += step >> 2;
    pred += (c & 8) ? -diff : diff;
    if (pred > 32767) pred = 32767; else if (pred < -32768) pred = -32768;
    idx += IDX_TAB[c];
    if (idx < 0) idx = 0; else if (idx > 88) idx = 88;
    pcm[i] = (int16_t)pred;
  }
  free(d);

  // replay at (clip rate / 16 kHz) * rate/100, linear interpolation, 16.16 fixed point
  uint32_t step16 = (uint32_t)((uint64_t)srate * rate100 * 65536u / (100u * XZV_RATE));
  if (!step16) step16 = 65536;
  int16_t buf[256];
  uint64_t pos = 0, end = (uint64_t)(n - 1) << 16;
  while (pos < end) {
    size_t k = 0;
    while (k < 256 && pos < end) {
      uint32_t i = (uint32_t)(pos >> 16), f = (uint32_t)(pos & 0xFFFF);
      int32_t a = pcm[i], b = pcm[i + 1];
      int32_t s = a + (int32_t)(((int64_t)(b - a) * f) >> 16);
      buf[k++] = (int16_t)((s * 5) >> 3);          // headroom, about -4 dB
      pos += step16;
    }
    out(buf, k);
  }
  free(pcm);
  return true;
}
