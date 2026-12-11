// [xiaozhi] Status cues and Pokemon cries for the care-call system.
//
// Arduino-free on purpose: the firmware's audio task and the emulator's WAV
// writer both call these, so what you hear in a preview file is exactly what
// the speaker plays. `pump(ms)` renders and outputs `ms` of audio from the
// synth; the caller owns the output.
#pragma once
#include <stdint.h>
#include "gbsynth.h"

typedef void (*XzPump)(uint32_t ms);

// One of the SFX_XZ_FIRST.. cues from audio.h.
void xzSfxRun(GbSynth &syn, uint8_t id, XzPump pump);
// A cry for species `dex` (1..999) in a CryMood.
void xzCryRun(GbSynth &syn, int16_t dex, uint8_t mood, XzPump pump);
