# Changelog

## v1.2.1 (2026-12-11)

- **Factory reset on the box:** hold VOL+ and VOL- together for 1.5 s. A
  confirmation screen asks before anything is erased: touch RESET (or press
  VOL+) to erase the save and start over at the region / starter pick; touch
  CANCEL, press VOL-, or wait 20 s to leave. Same as the serial `WIPE`
  command: touch calibration and the clock are kept.
- VOL+ / VOL- now change the volume when released, so holding both for the
  reset does not change it. BOOT still toggles the screen on press (a long
  BOOT hold is the board's hardware power-off).

## v1.2.0 (2026-12-11)

- **Every state uses the species' own cry.** Hungry, bored, tired, dirty,
  about to run away, ready to evolve, falling asleep, waking up and being
  petted all play the Pokémon's real cry, unchanged, instead of the
  synthesised voice. Cries come from the Pokémon Showdown cry library
  (`tools/fetch_cries.py`, needs ffmpeg) and are packed only for the species
  in the build, at 12 kHz IMA-ADPCM: all 790 + shinies + cries fit in the
  sprite partition (10.8 / 11.9 MB). A species without a cry plays one
  neutral sound.
- **Every action has a sound**, sampled from two CC0 creature packs (82
  clips, 0.3 MB, `sfx/`): any button press, VOL and power buttons, back,
  swipes, eating, bath, lights, tapping and hatching the egg, the three
  training minigames (hit, miss, punching bag), battles (hit, special move,
  status, super effective, faint, victory), level up, medals, evolution. A
  touch whose handler makes no sound of its own plays a tap or swipe sound.
  Effects with several clips pick one at random.
- New menuconfig menu **Am thanh**: `XZ_CRIES`, `XZ_CRY_DIR`, `XZ_CRY_RATE`,
  `XZ_SFX`, `XZ_SFX_DIR`. Without clips the old synth sounds still play.
- Cries are not stored in git (they are the games' audio); sound effects are
  CC0 (`sfx/CREDITS.md`). Release binaries include both.
- Emulator: `--demo sfx` and `--demo voice:<dex>` render the sampled sounds
  from the image named by `XZ_SPRITES`; `XZ_SNDLOG=1` logs every sound call.

## v1.1.0 (2026-12-11)

- **Care calls**, inspired by the Pokémon Friends Poké Ball: the Pokémon tells
  you what it needs with a sound, its own cry and, while the screen is off, the
  board's RGB LED.
  - Status cues: hungry, bored, tired, dirty, about to run away, ready to
    evolve, egg about to hatch, falling asleep, waking up.
  - Every species has its own cry, synthesised from its dex number (no
    sampled audio), in five moods: normal, happy, sad, tired, calling.
  - Reminders are timed from the game's own decay rates: a need starts
    calling about 15 minutes before it would cost a care mistake and calls
    again at half the remaining time (3 to 8 minutes); after a mistake, every
    15 minutes; total neglect, every 5 minutes. Silent while the Pokémon
    sleeps, in battles and LAN, and during eggs and farewells.
  - Settings (swipe down): new **CALL ON / OFF** switch.
  - Petting the Pokémon plays its happy cry.
- Emulator: `--wav out.wav --demo care` and `--demo cry:<dex>` render the new
  sounds; previews in `docs/audio-preview/`.

## v1.0.1 (2026-12-11)

- **LAN battle fix:** the link sent nothing between the squad exchange and the
  first move, so after 12 s of silence (lobby, reading the move menu, the host
  waiting for the guest) both boxes reported "the rival left" before the
  first turn. Idle links now send a keepalive. Link protocol bumped to 3:
  both boxes need v1.0.1.
- Battle menu (gyms and LAN): taller FIGHT / POKEMON / RUN and move buttons
  that fill the empty space below, move names and type chips in large text,
  larger narration text.
- Starter selection on a new game has a back button to choose the region
  again.
- Text never renders wider than the screen (long lines step down in size).

## v1.0 (2026-12-11)

First release of TamaPoke for XiaoZhi AI Box, based on TamaPoke v3.11.

- ESP-IDF v5.5 project with arduino-esp32 3.3.9 as a component.
- Board layer for the OSTB XiaoZhi 3st / D-Solution 2.0" box: NV3023 296×240
  SPI display, CST816S touch, ES8311 audio, battery ADC, BOOT/VOL buttons.
- Canvas that draws the game's 466×466 logical coordinates natively at
  296×240, with a rectangular home screen and widened menus with 1.5× text.
- Layout kept clear of the screen's rounded corners.
- 4-point touch calibration (first boot, VOL- at power-on, `TOUCHCAL`).
- Volume on the physical VOL+/VOL- buttons through the ES8311 DAC, with an
  on-screen level indicator.
- Software clock saved to NVS (no RTC chip on the board).
- Pokémon sprites compressed in a 11.9 MB flash partition instead of a microSD
  card; menuconfig chooses regions, individual Pokémon, evolution lines, gym
  teams and shinies. Release build: all 790 + shinies (6.26 MB).
- Headless emulator for 296×240 screenshots.
- Player's quick guide in Vietnamese (`docs/user-guide-vi.pdf`).

Known limitations: LAN battle not yet tested between two boxes; some small
labels in battle and party screens; microphone unused.
