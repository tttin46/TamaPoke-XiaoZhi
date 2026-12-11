# How the port works

The goal was to run upstream TamaPoke v3.11 with as few changes to the game
code as possible, so that upstream fixes stay easy to merge. The game sources
are in `main/game/` and every change to them is marked with a `[xiaozhi]`
comment (`grep -rn "\[xiaozhi\]" main/game`). Everything that is specific to
this board lives in `main/port/`, which comes first on the include path, so
its headers replace the libraries the game was written against.

```
            main/game (upstream TamaPoke)
   TamaPoke.ino  pet  battle  party  link  audio  sdmon  save ...
        │ includes Arduino_GFX_Library.h, TouchDrvCSTXXX.hpp,
        │ ESP_I2S.h, pin_config.h, rtcbat.h  (all resolved to main/port)
        ▼
            main/port (this board)
   canvas ── xz_display (NV3023, SPI DMA)
   touch shim (CST816S) ── xz_calib (4-point calibration)
   ESP_I2S shim (i2s_std) ── ES8311
   rtcbat (clock, battery ADC, BOOT/VOL buttons)
   xz_sprites (flash partition → PSRAM)
        ▼
   arduino-esp32 3.3.9 (component) + ESP-IDF 5.5
```

## Build

- ESP-IDF project with `espressif/arduino-esp32` as a component
  (`CONFIG_AUTOSTART_ARDUINO`, loop on core 1, 16 KB loop stack) and
  selective compilation of the Arduino libraries.
- `TamaPoke.ino` is a single large Arduino sketch that relies on the
  Arduino IDE generating function prototypes. `tools/mksketch.py` does the
  same at build time: it writes `proto.h` and a `sketch.cpp` that includes
  the sketch, into `build/.../gen`.
- `tools/mksprites.py` builds the sprite image from the menuconfig choices
  and `esptool_py_flash_to_partition` adds it to `idf.py flash`.

## Display and canvas

`main/port/Arduino_GFX_Library.h` replaces the "GFX Library for Arduino"
canvas the game draws on. The game still thinks in the **logical 466×466**
coordinates of the round screen. Instead of rendering 466×466 and scaling the
bitmap down (blurry text, black side bars), the canvas transforms **each draw
call** to the 296×240 panel and draws it at native resolution:

- positions and sizes scale by 240/466 (about 0.515), centred horizontally;
- the 5×7 font is drawn at a rounded scale (size 2 → 1:1, size 4 → 2:1);
  size 1 text, which would be unreadable, uses a dedicated 3×5 font
  (`font35.cpp`);
- rectangles that span the full logical width (sky, ground, menu
  backgrounds) are stretched to the panel edges;
- the round backdrop disc of menu screens (`fillCircle(233,233,r≥220)`) is
  drawn as a full-screen rectangle.

The frame buffer (296×240 RGB565) is sent by `xz_display.cpp` through the
ESP-IDF `esp_lcd` SPI panel IO in 20-row DMA strips, using the same init
sequence as the XiaoZhi firmware. Backlight is LEDC PWM on GPIO13.

### Rectangular layout

Transforming the round layout is not enough: the round design leaves most of
a wide screen empty and the text ends up tiny. Two mechanisms fix that:

1. **Home screen relayout** (`#if XZ_RECT` blocks in `TamaPoke.ino`). In
   logical units the panel spans `SCR_L = -54` to `SCR_R = 520`. The pet,
   the four action buttons, the stat bars, the name and the battery are
   placed for that wide area and kept away from the rounded corners
   (buttons at x 50 / 173 / 293 / 416, battery at x 404, y 12).
2. **Widened overlay screens** (menus, battle, gyms, party, Pokédex,
   dialogs). The canvas has `setWiden(w16, t16)`: x is stretched by
   `XZ_OV_W16/16 = 1.375` around the centre and text by
   `XZ_OV_T16/16 = 1.5`. Text that would overflow its design room is
   shrunk back automatically. Sprites are drawn between
   `gfx->spriteBegin(anchor)` and `gfx->spriteEnd()` so they move with the
   layout but are not distorted. The current widening factor is exported as
   `gXzW16`, and the touch layer applies the inverse so taps land on the
   stretched buttons.

## Touch

`main/port/TouchDrvCSTXXX.hpp` implements the small part of the
`TouchDrvCSTXXX` API the game uses, on top of a CST816S at 0x15. The INT pin
is not connected, so the game polls (`gTouchIrq` forced true).

The chip's axes do not match the panel, and they differ between batches, so
`xz_calib.cpp` asks for four taps at known points, tries every axis
swap/mirror combination with a least-squares linear fit per axis, and keeps
the best one. The result is stored in NVS namespace `xztouch`. It runs on
first boot, when VOL- is held at power-on, or on the serial command
`TOUCHCAL`.

## Audio

`main/port/ESP_I2S.h` is a minimal replacement for the Arduino `ESP_I2S`
library on top of ESP-IDF `i2s_std` (TX only), which also avoids pulling in
the MP3 decoder. The ES8311 is initialised over I2C and the NS4150 amplifier
is enabled on GPIO4.

Volume: the game's Game Boy synthesiser (`gbsynth.cpp`) originally scaled
its samples by the volume setting. On this codec that made low steps
inaudible, so the synthesiser now always runs at a fixed level and the
volume steps 0..10 drive the ES8311 DAC volume register (`0x32`, 3 dB per
step, step 10 = 0 dB, 0 = mute). The VOL+/VOL- buttons show a small volume
toast over the current screen (drawn through the canvas `overlay` hook just
before each flush).

## Care calls (status sounds)

`main/port/xz_care.cpp` watches the pet once per loop and decides when to
call; `main/port/xz_sfx.cpp` makes the sounds. Both are Arduino-free where
it matters, so the emulator's WAV writer plays exactly the firmware's code.

**Timing comes from the game's rules, not a fixed period.** `Pet::tick`
runs once a minute while awake: FOOD -2, ENE -1 (-2 overweight), HYG
-1 - 4 × droppings, JOY -1 (-2 more each if FOOD or HYG < 30). A care
mistake is counted when the lowest stat reaches 10, then not again for 60
minutes. For every need the module computes the minutes left before it
costs a mistake (ETA) and:

| Situation | Call |
|---|---|
| ETA ≤ 15 min | first call at once |
| still unresolved | again after ETA / 2, clamped to 3 to 8 min |
| mistake already counted (ETA 0) | every 15 min (60 min cooldown / 4) |
| everything at 0 (runaway clock running) | alarm every 5 min |
| ETA back above 25 min | need cleared |

At most one call every 90 s, the most urgent need first. No calls while the
Pokémon sleeps (needs have floors and no mistakes are counted), in a battle
or LAN link, during an egg, a farewell or the starter pick, or with the
**CALL** switch off (NVS key `tamapoke/call`). Falling asleep and waking up
only sound with the screen on.

**A call** = the species' own cry (see Sampled sounds below). With the screen off the RGB LED on GPIO48 flashes in the
need's colour (food orange, joy pink, energy blue, hygiene cyan, alarm red)
and then blinks once every 4 s until the need is cared for.

## Sampled sounds

All sounds live in the `sprites` partition next to the sprites, packed by
`tools/mksprites.py` through `tools/mkvoices.py`, and are played by
`main/port/xz_voice.cpp`:

| Key | Content | Source |
|---|---|---|
| `0xC000 \| dex` | the species' cry | `cries/<dex>.wav`, fetched by `tools/fetch_cries.py` from the Pokémon Showdown cry library; only species in the build |
| `0xE000 \| id << 4 \| variant` | effect `id` (= `enum Sfx`) | `sfx/<name>_<n>.wav`, CC0, made by `tools/sfx/make_sfx.py` |

Each clip is "XZV1": a 16-byte header (magic, sample rate, sample count,
initial predictor and step index) and IMA-ADPCM nibbles, zlib-compressed in
the image like the sprites. The player decodes a clip into a heap buffer and
resamples it to the 16 kHz I2S output with linear interpolation. Cries are
stored at `XZ_CRY_RATE` (12 kHz by default), effects at 16 kHz.

`audio.cpp` routes the queue:

- an effect id plays a random variant of its clip, else the old synth tone;
- `sfxCry(dex, mood)` plays the species' cry whatever the mood; with no cry
  for that species, the `neutral` effect; with no clips at all, the synth cue
  and a cry generated from the dex number (`xz_sfx.cpp`); the egg (dex 0)
  uses the `egg` effect.

`audioSerial()` counts every `sfxPlay` / `sfxCry`. `handleTouch()` reads it
around each tap or swipe and plays `SFX_TAP` / `SFX_SWIPE` if the handler made
no sound, so every touch is heard.

The audio queue carries 16-bit items: an SFX id, or `0x8000 | mood << 10 |
dex` for a cry.

## Clock, battery and buttons

`main/port/rtcbat.cpp` implements upstream's `rtcbat.h` interface:

- **Clock:** there is no RTC chip. The ESP32-S3 system clock keeps running
  through deep sleep and soft resets; the epoch is saved to NVS (`xzclk`)
  every 10 minutes and restored at boot after a power loss. Times before
  2025-01-01 are treated as "not set".
- **Battery:** ADC on GPIO17 with the voltage table from the XiaoZhi
  firmware; GPIO47 low means charging.
- **Buttons:** BOOT short press toggles the screen (upstream used the AXP2101
  PWR key); VOL+/VOL- change the volume. `BTN` on the serial console prints
  their state.

## Sprites

See [SPRITES.md](SPRITES.md). `sdmon.cpp` keeps its API; under
`XZ_FLASH_SPRITES` it reads from `xz_sprites.cpp` instead of the SD card, and
a region counts as present when its three starters are in flash.

## LAN battle

`link.cpp` / `linknow.cpp` are upstream's ESP-NOW code, unchanged: fixed
Wi-Fi channel 1, no access point or credentials. v1.0.1 adds a keepalive
(`LM_PING`): upstream sent nothing while both sides were idle in the lobby or
the move menu, and the 12 s battle timeout then ended the fight before the
first turn. Both boxes must run the same link protocol (`LINK_PROTO` 3).

## Emulator

`tools/emu` compiles the game and the same canvas, sprite loader and
calibration code for the host, with stubs for Arduino, Wire, Preferences and
SDL. `--shot <name>` sets up a screen, renders it and writes a 296×240 PPM.
It was used to check every screen's layout before flashing.
