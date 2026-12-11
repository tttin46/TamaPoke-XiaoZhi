// [xiaozhi] Care calls.
//
// Instead of a fixed reminder period, every cue is timed from TamaPoke's own
// rules (pet.cpp, Pet::tick, one tick per minute while awake):
//
//   FOOD  -2 / min
//   ENE   -1 / min, -2 when overweight (weight > 50)
//   HYG   -1 / min, plus -4 for every dropping on screen (up to 3)
//   JOY   -1 / min, plus -2 if FOOD < 30, plus -2 if HYG < 30
//
// and a CARE MISTAKE is counted when the lowest stat reaches 10 (then not
// again for 60 min). So for each need we know how many minutes are left before
// it costs a mistake (its ETA). A need starts calling once its ETA is inside
// the warning window, and calls again at half the remaining time, so the
// calls come closer together as the mistake approaches. Once the mistake has
// happened, the next one is 60 min away and the call repeats four times in
// that hour. Total neglect (everything at 0, the runaway clock running) is an
// alarm every few minutes.
//
// Nothing calls while the Pokemon sleeps (its needs have floors then and no
// mistakes are counted), during a battle or a LAN link, during an egg or a
// farewell, or when the switch in the settings is off.
#include "xz_care.h"
#include "pet.h"
#include "audio.h"
#include "pin_config.h"
#include <Arduino.h>
#include <Preferences.h>

extern Pet pet;

#define MIN_MS 60000UL
#define CARE_MISTAKE_AT 10        // Pet::tick: lowestStat() <= 10
#define CARE_MISTAKE_GAP 60       // Pet::tick: mistakeCooldown = 60
#define WARN_ETA 15               // start calling 15 min before a mistake
#define CLEAR_ETA 25              // ...and stop once it is 25 min away again
#define CALL_MIN 3                // never closer than this (minutes)
#define CALL_MAX 8
#define AFTER_MISTAKE (CARE_MISTAKE_GAP / 4)
#define ALARM_EVERY 5             // total neglect
#define CUE_GAP_MS 90000UL        // between any two calls

enum { N_FOOD, N_JOY, N_ENE, N_HYG, N_COUNT };
// the voice for each need (audio.cpp falls back to synth cue + cry)
static const uint8_t NEED_MOOD[N_COUNT] = { CRY_HUNGRY, CRY_BORED, CRY_TIRED, CRY_DIRTY };
// LED colour per need (dim: it is a status light, not a torch)
static const uint8_t NEED_RGB[N_COUNT + 1][3] = {
  {40, 18, 0}, {36, 0, 24}, {0, 10, 40}, {0, 32, 28}, {48, 0, 0},   // last: alarm
};

static bool gCalls = true;
static bool gActive[N_COUNT];
static uint32_t gNextAt[N_COUNT];
static uint32_t gLastCue = 0, gNextAlarm = 0;
static int gLedNeed = -1;            // colour shown while the screen is off
static uint32_t gFlashUntil = 0;
static bool gLedLit = false;
static bool gWasSleeping = false, gEggCalled = false, gEggSeen = false;

static void led(uint8_t r, uint8_t g, uint8_t b) {
#ifdef ESP_PLATFORM
  rgbLedWrite(LED_PIN, r, g, b);
#else
  (void)r; (void)g; (void)b;
#endif
}

bool xzCareCalls() { return gCalls; }
void xzCareSetCalls(bool on) {
  gCalls = on;
  Preferences p;
  p.begin("tamapoke", false);
  p.putBool("call", on);
  p.end();
}

void xzCareBegin() {
  Preferences p;
  p.begin("tamapoke", true);
  gCalls = p.getBool("call", true);
  p.end();
  led(0, 0, 0);
}

static uint8_t rateOf(int n) {
  switch (n) {
    case N_FOOD: return 2;
    case N_ENE:  return (uint8_t)(1 + (pet.weight > 50 ? 1 : 0));
    case N_HYG:  return (uint8_t)(1 + 4 * pet.poops);
    default:     return (uint8_t)(1 + (pet.fullness < 30 ? 2 : 0) + (pet.hygiene < 30 ? 2 : 0));
  }
}
static uint8_t statOf(int n) {
  switch (n) {
    case N_FOOD: return pet.fullness;
    case N_ENE:  return pet.energy;
    case N_HYG:  return pet.hygiene;
    default:     return pet.joy;
  }
}
// minutes until this stat costs a care mistake; 0 = already there
static uint16_t etaOf(int n) {
  uint8_t v = statOf(n);
  if (v <= CARE_MISTAKE_AT) return 0;
  uint8_t r = rateOf(n);
  return (uint16_t)((v - CARE_MISTAKE_AT + r - 1) / r);
}
static uint32_t intervalFor(uint16_t eta) {
  if (eta == 0) return AFTER_MISTAKE * MIN_MS;
  uint16_t m = eta / 2;
  if (m < CALL_MIN) m = CALL_MIN;
  if (m > CALL_MAX) m = CALL_MAX;
  return m * MIN_MS;
}

static void cue(uint8_t mood, bool screenOff, int ledNeed, uint32_t now) {
  int16_t dex = pet.speciesId > 0 ? pet.speciesId : 0;
  sfxCry(dex, mood);
  if (screenOff && mood != CRY_ALARM) sfxCry(dex, CRY_CALL);   // and it calls for you
  gLastCue = now;
  gFlashUntil = now + 1500;          // a burst of flashes with the sound
  if (ledNeed >= 0) gLedNeed = ledNeed;
}

static void ledTick(uint32_t now, bool screenOff) {
  bool want = false;
  if (screenOff && gLedNeed >= 0) {
    if (now < gFlashUntil) want = ((now / 150) % 2) == 0;     // quick flashes
    else want = (now % 4000) < 120;                            // a heartbeat
  }
  if (want != gLedLit) {
    gLedLit = want;
    const uint8_t *c = NEED_RGB[gLedNeed < 0 ? 0 : gLedNeed];
    if (want) led(c[0], c[1], c[2]); else led(0, 0, 0);
  }
}

void xzCareTick(uint32_t now, bool screenOff, bool busy) {
  // falling asleep / waking up: only with the screen on, never at 6 am in a
  // dark room
  if (pet.sleeping != gWasSleeping) {
    gWasSleeping = pet.sleeping;
    if (gCalls && !screenOff && !busy) {
      sfxCry(pet.speciesId > 0 ? pet.speciesId : 0, pet.sleeping ? CRY_SLEEP : CRY_WAKE);
    }
  }
  // the egg: one crackle a minute before it hatches on its own (3 min)
  if (pet.isEgg()) {
    if (!gEggSeen) { gEggSeen = true; gEggCalled = false; }
    if (!gEggCalled && pet.ageMinutes >= 2) {
      gEggCalled = true;
      if (gCalls && !busy) sfxCry(0, CRY_EGG);
    }
  } else {
    gEggSeen = false;
  }

  bool quiet = !gCalls || busy || pet.sleeping || pet.isEgg() ||
               pet.ceremony != CER_NONE || pet.awaitingStarter();
  if (quiet) {
    for (int n = 0; n < N_COUNT; n++) gActive[n] = false;
    gLedNeed = -1;
    ledTick(now, screenOff);
    return;
  }

  // total neglect: the runaway clock is running
  if (pet.inTotalNeglect()) {
    if (now >= gNextAlarm && now - gLastCue >= CUE_GAP_MS / 3) {
      cue(CRY_ALARM, screenOff, N_COUNT, now);
      gNextAlarm = now + ALARM_EVERY * MIN_MS;
    }
    ledTick(now, screenOff);
    return;
  }
  gNextAlarm = 0;

  int due = -1;
  uint16_t dueEta = 0xFFFF;
  int worst = -1;
  uint16_t worstEta = 0xFFFF;
  for (int n = 0; n < N_COUNT; n++) {
    uint16_t eta = etaOf(n);
    if (!gActive[n] && eta <= WARN_ETA) {
      gActive[n] = true;
      gNextAt[n] = now;                // first call straight away
    } else if (gActive[n] && eta >= CLEAR_ETA) {
      gActive[n] = false;              // cared for
    }
    if (!gActive[n]) continue;
    if (eta < worstEta) { worstEta = eta; worst = n; }
    if (now >= gNextAt[n] && eta < dueEta) { dueEta = eta; due = n; }
  }
  gLedNeed = worst;

  if (due >= 0 && now - gLastCue >= CUE_GAP_MS) {
    cue(NEED_MOOD[due], screenOff, due, now);
    gNextAt[due] = now + intervalFor(dueEta);
    // the others wait at least a gap, so two needs do not call back to back
    for (int n = 0; n < N_COUNT; n++)
      if (n != due && gActive[n] && gNextAt[n] < now + CUE_GAP_MS) gNextAt[n] = now + CUE_GAP_MS;
  }
  ledTick(now, screenOff);
}

// ---- per-species voice pitch (xz_voice.h) ----
#include "dex.h"
#include "xz_voice.h"
// Bigger, stronger and final-stage species get a deeper, slower voice; babies
// and first stages a higher, quicker one. Base stat total stands in for size
// (the dex has no weight), with a little per-species jitter so two species of
// the same strength still differ.
uint8_t xzSpeciesRate(int16_t dex) {
  if (dex < 1 || dex > DEX_COUNT) return 100;
  const DexEntry &e = DEX_TBL[dex];
  int bst = e.bHp + e.bAtk + e.bDef + e.bSpe + e.bSpA + e.bSpD;
  int r = 125 - (bst - 200) * 45 / 480;            // 200 -> 125, 680 -> 80
  if (e.evolvesTo) r += 4;                          // not fully grown yet
  uint32_t h = (uint32_t)dex * 2654435761u;
  r += (int)((h >> 24) % 9) - 4;                    // +-4 %
  if (r < 75) r = 75;
  if (r > 130) r = 130;
  return (uint8_t)r;
}
