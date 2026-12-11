// [xiaozhi] Sampled sounds from the "sprites" partition (tools/mkvoices.py).
//
//  - effects: CC0 creature clips (sfx/ in the repo), key 0xE000 | id << 4 | variant,
//    id = enum Sfx; a variant is picked at random each time.
//  - cries:   each species' own cry (cries/, fetched by tools/fetch_cries.py),
//    key 0xC000 | dex. Played as is for every state the Pokemon shows.
// Clips are "XZV1" IMA-ADPCM whose header carries their sample rate; they are
// resampled to the 16 kHz output here.
#pragma once
#include <stdint.h>
#include <stddef.h>

#define XZS_KEY(id, var) ((uint16_t)(0xE000 | ((id) << 4) | (var)))
#define XZC_KEY(dex) ((uint16_t)(0xC000 | (dex)))
#define XZV_RATE 16000   // output rate

typedef void (*XzPcmOut)(const int16_t *pcm, size_t n);

// Plays one clip at rate100 / 100 speed. false if it is not in flash.
bool xzClipPlay(uint16_t key, uint8_t rate100, XzPcmOut out);
bool xzSfxHas(uint8_t id);
bool xzSfxClip(uint8_t id, XzPcmOut out);     // a random variant of effect id
bool xzCryHas(int16_t dex);
bool xzCryClip(int16_t dex, XzPcmOut out);    // the species' own cry
// Per-species replay rate, x100 (75..130), for the synth cry fallback.
uint8_t xzSpeciesRate(int16_t dex);
