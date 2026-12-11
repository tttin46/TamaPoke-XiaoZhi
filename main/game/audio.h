#pragma once
#include <stdint.h>

// Efectos de sonido del juego (cola, no bloqueante). El orden coincide con la
// tabla SFX de audio.cpp.
enum Sfx : uint8_t {
  SFX_TAP = 0,  // tocar / boton
  SFX_EAT,      // comer
  SFX_PLAY,     // punto del minijuego / golpe
  SFX_HEART,    // le gusta / mimo
  SFX_HATCH,    // eclosion
  SFX_EVOLVE,   // evolucion
  SFX_MEDAL,    // medalla / hito
  SFX_DENY,     // accion no permitida
  SFX_BYE,      // despedida
  SFX_LEVEL,    // sube de nivel
  // battle cues: a fight in silence is what made it feel flat
  SFX_HIT,      // a physical move landing
  SFX_BEAM,     // a special move
  SFX_STATUS,   // a status move or an ailment taking hold
  SFX_SUPER,    // super effective
  SFX_FAINT,    // something goes down
  SFX_VICTORY,  // the fight is won
  // [xiaozhi] every activity has a sound (sampled CC0 clips, sfx/ in the repo)
  SFX_BACK,     // leave a screen / minigame
  SFX_SWIPE,    // page or screen swipe
  SFX_BATH,     // bath bubbles
  SFX_LIGHT,    // lights on/off, screen on/off
  SFX_MISS,     // minigame miss
  SFX_PUNCH,    // training sack hit
  SFX_EGGTAP,   // tapping the egg
  SFX_NEUTRAL,  // a species with no cry in flash: one neutral creature sound
  // [xiaozhi] status cues (port/xz_sfx.cpp)
  SFX_XZ_FIRST,
  SFX_HUNGRY = SFX_XZ_FIRST,  // food running low: stomach rumble
  SFX_BORED,    // joy running low
  SFX_YAWN,     // energy running low
  SFX_DIRTY,    // hygiene low / droppings
  SFX_ALARM,    // about to run away
  SFX_EVOREADY, // ready to evolve
  SFX_EGG,      // the egg is about to hatch
  SFX_LULLABY,  // falls asleep
  SFX_MORNING,  // wakes up
  SFX_COUNT
};

// [xiaozhi] the Pokemon's voice. With the species' cry in flash
// (port/xz_voice.cpp) that cry is played, the same for every mood; without it
// a neutral effect clip (SFX_NEUTRAL); with no clips at all the synth cue and cry.
enum CryMood : uint8_t {
  CRY_NORMAL = 0, CRY_HAPPY, CRY_SAD, CRY_TIRED, CRY_CALL,
  CRY_HUNGRY, CRY_BORED, CRY_DIRTY, CRY_ALARM, CRY_EVO,
  CRY_SLEEP, CRY_WAKE, CRY_EGG, CRY_GIGGLE, CRY_STARTLE,
  CRY_KINDS
};
void sfxCry(int16_t dex, uint8_t mood);   // dex 0 = no species (egg): neutral pitch

// Background music. One square-wave voice and a single blocking audio task, so
// this is not mixed with the effects -- the task plays the tune a note at a
// time and hands the voice to any effect that arrives, resuming after. An
// effect therefore always cuts through, which is what you want anyway.
enum Music : uint8_t { MUS_NONE = 0, MUS_BATTLE, MUS_VICTORY };
void audioMusic(uint8_t id);

// 0..10. Stored, and applied as the square wave's amplitude; 0 is silence
// without disabling the system, which is what a mute expects to do.
void audioSetVolume(uint8_t v);
uint8_t audioVolume();

void audioBegin();          // init ES8311 + I2S + amplificador + tarea de audio
void sfxPlay(uint8_t id);   // encola un efecto (no bloquea el loop)
// [xiaozhi] bumps on every sfxPlay/sfxCry: lets the touch handler add a tap
// sound to a gesture whose handler made none, so every press is heard.
uint32_t audioSerial();
void audioSetEnabled(bool on);
bool audioEnabled();
