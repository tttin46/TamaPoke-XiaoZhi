// [xiaozhi] Status cues and procedural Pokemon cries. See xz_sfx.h.
#include "xz_sfx.h"
#include "audio.h"
#include <math.h>

static uint16_t gbOf(float hz) {
  if (hz < 70) hz = 70;
  int32_t f = 2048 - (int32_t)(131072.0f / hz);
  return (uint16_t)(f < 0 ? 0 : f > 2047 ? 2047 : f);
}

struct XNote { uint16_t hz, ms; };
struct XCue { const XNote *n; uint8_t len; uint8_t kind; };   // kind 0 pulse, 1 noise, 2 glide

// Short, distinct shapes, so each need is recognisable without looking:
// falling = something is missing, rising = something good.
static const XNote C_HUNGRY[]  = {{330, 90}, {0, 30}, {262, 90}, {0, 30}, {196, 170}};
static const XNote C_BORED[]   = {{392, 130}, {349, 130}, {294, 220}};
static const XNote C_YAWN[]    = {{740, 0}, {300, 520}};                 // glide from -> to
static const XNote C_DIRTY[]   = {{0, 70}, {0, 60}, {0, 90}};            // noise bursts
static const XNote C_ALARM[]   = {{1568, 80}, {0, 60}, {1568, 80}, {0, 60}, {1568, 80},
                                  {0, 60}, {1175, 220}};
static const XNote C_EVO[]     = {{523, 60}, {659, 60}, {784, 60}, {1047, 60}, {1319, 60},
                                  {1568, 180}};
static const XNote C_EGG[]     = {{0, 25}, {0, 90}, {0, 25}, {0, 220}, {0, 25}, {0, 90}, {0, 25}};
static const XNote C_LULLABY[] = {{659, 220}, {587, 220}, {523, 260}, {392, 420}};
static const XNote C_MORNING[] = {{523, 90}, {659, 90}, {784, 90}, {1047, 200}};

#define N(a) (uint8_t)(sizeof(a) / sizeof(a[0]))
static const XCue CUES[SFX_COUNT - SFX_XZ_FIRST] = {
  {C_HUNGRY, N(C_HUNGRY), 0}, {C_BORED, N(C_BORED), 0}, {C_YAWN, N(C_YAWN), 2},
  {C_DIRTY, N(C_DIRTY), 1},   {C_ALARM, N(C_ALARM), 0}, {C_EVO, N(C_EVO), 0},
  {C_EGG, N(C_EGG), 1},       {C_LULLABY, N(C_LULLABY), 0}, {C_MORNING, N(C_MORNING), 0},
};

void xzSfxRun(GbSynth &syn, uint8_t id, XzPump pump) {
  if (id < SFX_XZ_FIRST || id >= SFX_COUNT) return;
  const XCue &c = CUES[id - SFX_XZ_FIRST];
  if (c.kind == 2) {                       // a slide, in 20 ms steps
    float a = c.n[0].hz, b = c.n[1].hz;
    int steps = c.n[1].ms / 20;
    for (int k = 0; k < steps; k++) {
      float t = (float)k / (steps - 1);
      syn.note(0, gbOf(a + (b - a) * t), 2, k > steps - 4 ? 8 : 12, 0, 0, 20);
      pump(20);
    }
    syn.silence(0);
    pump(30);
    return;
  }
  for (uint8_t i = 0; i < c.len; i++) {
    const XNote &n = c.n[i];
    bool sound = (i % 2 == 0) || n.hz;     // noise cues: odd entries are gaps
    if (c.kind == 1) {
      if (sound) syn.noise(13, -1, 1, n.ms, (uint16_t)(id == SFX_DIRTY ? 24 + i * 6 : 3));
      else syn.silence(2);
    } else if (n.hz) {
      syn.note(0, gbOf(n.hz), 1, 13, -1, 6, n.ms);
    } else {
      syn.silence(0);
    }
    pump(n.ms);
  }
  syn.silence(0);
}

static uint32_t mix(uint32_t x) {
  x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
  return x;
}

// Every species gets its own voice from its dex number: base pitch, contour,
// pulse width, length, a noisy "growl" onset and a fifth above for some. The
// mood bends the same voice: happy higher and quicker ending upward, sad lower
// and slower ending downward, tired lower still with a long fall, and a call
// is the plain cry said twice.
void xzCryRun(GbSynth &syn, int16_t dex, uint8_t mood, XzPump pump) {
  if (dex < 1) dex = 1;
  uint32_t h = mix((uint32_t)dex * 2654435761u + 17u);
  float base = 240.0f + (float)(h % 560);          // 240..800 Hz
  int shape = (h >> 10) & 3;
  uint8_t duty = (uint8_t)((h >> 12) % 3);
  int segs = 6 + (int)((h >> 14) % 5);              // 6..10 steps
  int seg = 22 + (int)((h >> 17) % 18);             // 22..39 ms each
  bool growl = ((h >> 20) % 3) == 0;
  bool fifth = ((h >> 22) & 1) != 0;

  float pm = 1.0f, tm = 1.0f, bend = 0.0f;
  int reps = 1;
  switch (mood) {
    case CRY_HAPPY: pm = 1.22f; tm = 0.8f; bend = 0.28f; break;
    case CRY_SAD:   pm = 0.82f; tm = 1.35f; bend = -0.30f; break;
    case CRY_TIRED: pm = 0.72f; tm = 1.7f; bend = -0.45f; break;
    case CRY_CALL:  reps = 2; break;
    default: break;
  }
  int ms = (int)(seg * tm);
  for (int r = 0; r < reps; r++) {
    if (growl) syn.noise(8, -1, 1, (uint32_t)ms, 2);
    for (int k = 0; k < segs; k++) {
      float t = (float)k / (float)(segs - 1);
      float c;
      switch (shape) {
        case 0: c = 1.0f + 0.35f * sinf(3.14159f * t); break;      // up and over
        case 1: c = 1.3f - 0.5f * t; break;                        // falling
        case 2: c = 1.0f + ((k & 1) ? 0.08f : -0.08f) + 0.1f * t; break;  // warble
        default: c = (k < segs / 2) ? 1.0f : 1.33f; break;          // two-tone
      }
      float f = base * pm * c * (1.0f + bend * t * t);
      uint8_t vol = (uint8_t)(k == segs - 1 ? 10 : 13);
      syn.note(0, gbOf(f), duty, vol, 0, 0, (uint32_t)ms);
      if (fifth) syn.note(1, gbOf(f * 1.5f), 2, 5, 0, 0, (uint32_t)ms);
      pump((uint32_t)ms);
    }
    syn.silence(0);
    syn.silence(1);
    syn.silence(2);
    pump(r + 1 < reps ? 140 : 40);
  }
}
