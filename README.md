# TamaPoke for XiaoZhi AI Box

![Version](https://img.shields.io/badge/version-1.2.1-8A2BE2)
![Board](https://img.shields.io/badge/board-XiaoZhi%20AI%20Box%20(ESP32--S3)-E7352C?logo=espressif&logoColor=white)
![ESP-IDF](https://img.shields.io/badge/ESP--IDF-v5.5-blue?logo=espressif&logoColor=white)
![Code](https://img.shields.io/badge/code-MIT-blue)

**Tiếng Việt:** [README.vi.md](README.vi.md)

A Pokémon-style virtual pet (tamagotchi) for the **XiaoZhi AI Box**: the
ESP32-S3 desk box with a 2.0" 296×240 screen, touch and a speaker that
normally runs the XiaoZhi AI assistant. This firmware replaces the
assistant with a full game: raise a Pokémon, evolve it, hatch eggs, fill the
Pokédex, beat the gyms, and battle a friend's box over the air.

This project is a **hardware port** of [TamaPoke](https://github.com/DylanPDao/TamaPoke)
(firmware v3.11), which was written for a round 466×466 AMOLED board. The
game logic is upstream's, almost line for line; this repository adds the
board layer, a rectangular-screen layout, flash-based sprites and an ESP-IDF
build.

> ### Credits first
> TamaPoke was created by **Quique Tortosa** ([socquique/TamaPoke](https://github.com/socquique/TamaPoke))
> and extended in the [DylanPDao/TamaPoke](https://github.com/DylanPDao/TamaPoke) fork.
> All of the game, its art pipeline and its music engine is their work. If you
> enjoy this port, please star the originals.
>
> **Personal, non-commercial fan project.** The code is MIT. Pokémon names and
> sprites are © Nintendo / Game Freak / The Pokémon Company; the pixel art comes
> from [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab) (CC BY-NC 4.0).
> Species cries are © Nintendo / Game Freak / The Pokémon Company, fetched from
> the Pokémon Showdown library at build time and not stored here. Sound effects
> are CC0 ([sfx/CREDITS.md](sfx/CREDITS.md)).
> Do not sell devices or firmware built from this project.

> **Flashing this firmware erases the XiaoZhi AI assistant firmware.** You can
> put XiaoZhi back later by flashing its own image again.

## Screens

Taken with the headless emulator in `tools/emu`, so they are pixel-exact
(296×240, shown at 2×).

| Home | Evolving | Pick a starter |
|---|---|---|
| <img src="docs/screens/home.png" width="260"> | <img src="docs/screens/evolve.png" width="260"> | <img src="docs/screens/starter.png" width="260"> |

| Battle | Gyms | LAN battle |
|---|---|---|
| <img src="docs/screens/battle.png" width="260"> | <img src="docs/screens/gyms.png" width="260"> | <img src="docs/screens/lan.png" width="260"> |

| Stats and training | Moves | Party and box |
|---|---|---|
| <img src="docs/screens/stats.png" width="260"> | <img src="docs/screens/moves.png" width="260"> | <img src="docs/screens/box.png" width="260"> |

## Features

Everything from TamaPoke v3.11 is kept:

- **Care:** four needs (food, energy, joy, hygiene) that drop in real time,
  even while the screen is off; feeding, sleeping, bathing, training.
- **Growth:** one level per real hour (cap 100), evolutions at the real levels,
  Eevee's branched evolutions, "EVOLVE!" button with an option to wait.
- **Eggs:** rarity tiers (common, rare, legendary), shinies (1/48, up to 1/8
  with good care), three endings (passing on, release, retire).
- **Battle:** turn-based with the real type chart, STAB, status ailments, IVs,
  TMs, training stats; Game Boy style music and sound effects.
- **Gyms:** Kanto, Johto, Hoenn, Sinnoh and Unova, each with 8 leaders, the
  Elite 4 and the champion, on EASY and HARD.
- **Party and box:** up to 6 in the party, the rest in the box.
- **LAN battle:** two boxes battle each other over ESP-NOW, no Wi-Fi router or
  setup needed.
- **Pokédex** with thumbnails, **6 UI languages**, a clock and battery gauge.
- **Care calls (new in this port):** the Pokémon calls you with its own cry and
  the RGB LED when it gets hungry, bored, tired or dirty, timed from the game's
  own decay rates. Switch: settings → CALL ON/OFF.
- **Real sounds (v1.2):** every state is voiced by the species' own cry (from
  the Pokémon Showdown cry library), and every action, from any button press
  to feeding, bathing, the training minigames and battles, plays a sampled
  creature sound from two CC0 packs. Listen in
  [docs/audio-preview](docs/audio-preview).

What changes on this hardware:

| | Original TamaPoke | This port |
|---|---|---|
| Screen | round 466×466 AMOLED (QSPI) | 296×240 TFT, NV3023 (SPI), rounded corners |
| Layout | round | rebuilt for a wide rectangle; bigger text in menus |
| Touch | CST9217 | CST816S, with a 4-point calibration screen |
| Sprites | microSD card | compressed in flash, chosen at build time in **menuconfig** |
| Power key | AXP2101 PWR button | BOOT button |
| Volume | in the settings menu | physical VOL+ / VOL- buttons (and the menu) |
| Clock | PCF85063 RTC | software clock kept in NVS (no RTC chip) |
| Build | Arduino CLI | ESP-IDF v5.5 with arduino-esp32 as a component |

## Supported hardware

The "XiaoZhi AI Box" sold as **OSTB XiaoZhi 3st / D-Solution 2.0"** (2-mic
version). In Vietnam the same board is sold as the **Loa AI DS-02** (AI
speaker DS-02: 48 × 40 × 25 mm, 600 mAh battery, five colours); see
[docs/HARDWARE.md](docs/HARDWARE.md#retail-product-loa-ai-ds-02-vietnam).

<img src="docs/images/loa-ai-ds-02.jpg" width="420" alt="Loa AI DS-02">

- ESP32-S3 **N16R8** (16 MB flash, 8 MB octal PSRAM)
- 2.0" 296×240 SPI LCD, NV3030B/NV3023 controller
- CST816S capacitive touch, ES8311 codec + NS4150 amplifier
- BOOT, VOL+ and VOL- buttons, battery with charge detection

Pins, partitions and other details: [docs/HARDWARE.md](docs/HARDWARE.md).
Other XiaoZhi boards use different screens and pins and are not supported
without changes to `main/port/pin_config.h` and `main/port/xz_display.cpp`.

## Quick start: flash the prebuilt firmware

Download `tamapoke-xiaozhi-vX.Y-full.bin` from the
[latest release](https://github.com/tttin46/TamaPoke-XiaoZhi/releases/latest). It contains every Pokémon from
Kanto to Alola (790, plus shinies).

**In the browser (Chrome or Edge, no install):**

1. Connect the box with a USB-C data cable. If no serial port appears, hold
   **BOOT**, press reset (or replug), then release BOOT.
2. Open <https://espressif.github.io/esptool-js/>, set the baud rate to
   460800, click **Connect** and pick the box's port.
3. Click **Erase Flash** (needed the first time, it wipes XiaoZhi).
4. Flash Address `0x0`, choose `tamapoke-xiaozhi-vX.Y-full.bin`, click **Program**.
5. Press reset or replug the cable.

**From the command line:**

```
pip install esptool
esptool --chip esp32s3 -p COM5 -b 460800 erase-flash
esptool --chip esp32s3 -p COM5 -b 460800 write-flash 0x0 tamapoke-xiaozhi-vX.Y-full.bin
```

On first boot the box shows a **touch calibration** screen: tap the four `+`
marks in turn. Then pick a region and a starter, and the game begins.

Updating later **without losing your save**: see
[docs/FLASHING.md](docs/FLASHING.md#update-without-losing-the-save).

## Controls

| Button | Action |
|---|---|
| BOOT, short press | screen off / on |
| VOL+ / VOL- | volume 0 to 10 (shown on screen); 0 mutes |
| Hold VOL- while powering on | redo touch calibration |
| Hold VOL+ and VOL- together (1.5 s) | **Factory reset** screen: erase the save and pick a new Pokémon (touch calibration and clock are kept) |

| Touch | Action |
|---|---|
| Tap the name at the top | stat card, Pokédex, settings, rest |
| Tap the Pokémon | pet it (joy and bond) |
| Swipe up | profile, battle, moves, training |
| Swipe down | settings: clock, sound, language |
| Swipe left | gyms and LAN battle |
| Swipe right | party and box |
| Hold the Pokémon 3 s | release it (it waits in the party) |
| Tap the egg 3 times | hatch now |

The four buttons on the home screen: **apple** (feed), **moon** (sleep),
**bubbles** (bath), **dumbbell** (train).

A printable 3-page player's guide in Vietnamese is in
[docs/user-guide-vi.pdf](docs/user-guide-vi.pdf).

## Build it yourself

Short version (details, offline builds and the emulator are in
[docs/BUILDING.md](docs/BUILDING.md)):

```
# 1. ESP-IDF v5.5 installed and exported
# 2. sprites: download https://github.com/DylanPDao/TamaPoke as ZIP and unzip
#    it NEXT TO this folder, so that ../TamaPoke-main/web/sprites-*.pak exists
git clone https://github.com/tttin46/TamaPoke-XiaoZhi
cd TamaPoke-XiaoZhi
python tools/fetch_cries.py   # 3. optional: species cries into cries/ (needs ffmpeg)
idf.py set-target esp32s3
idf.py menuconfig        # "TamaPoke (Xiaozhi 3st)": screen, touch, Pokémon
idf.py build
idf.py -p COM5 erase-flash flash monitor
```

### Choosing which Pokémon go into the firmware

`idf.py menuconfig` → **TamaPoke (Xiaozhi 3st)** → **Pokemon nap vao firmware (sprite)**:
whole regions, a free list such as `pikachu, 1, 4, 7, 147-149, gengar`, and
switches for evolution lines, gym teams and shinies. Starters are always
added. Everything (790 + shinies) takes 6.3 MB of the 11.9 MB sprite
partition. See [docs/SPRITES.md](docs/SPRITES.md).

## Documentation

| File | Contents |
|---|---|
| [docs/HARDWARE.md](docs/HARDWARE.md) | board, pins, partition table, what replaces the missing RTC/PMU/SD |
| [docs/FLASHING.md](docs/FLASHING.md) | full image, update keeping the save, restoring XiaoZhi |
| [docs/BUILDING.md](docs/BUILDING.md) | ESP-IDF setup, menuconfig options, offline build, emulator |
| [docs/SPRITES.md](docs/SPRITES.md) | how sprites are selected, packed and loaded |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | how the port works: canvas transform, layout, touch, audio, clock |
| [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md) | screen, touch, sound, clock, serial commands |
| [docs/user-guide-vi.pdf](docs/user-guide-vi.pdf) | player's quick guide (Vietnamese) |
| [CHANGELOG.md](CHANGELOG.md) | release history |

## Project layout

```
main/game/        upstream TamaPoke v3.11 sources; port edits marked [xiaozhi]
main/port/        board layer (display, canvas, touch, audio, clock, battery, buttons, sprites)
main/Kconfig.projbuild   menuconfig: screen, touch, Pokémon selection
tools/mksketch.py generates prototypes for TamaPoke.ino at build time
tools/mksprites.py packs the chosen sprites into the "sprites" partition image
tools/emu/        headless/SDL emulator for screenshots (Linux, macOS, WSL)
partitions.csv    nvs, 4 MB app, 11.9 MB sprites
```

## Known limitations

- LAN battle: fixed in v1.0.1 (keepalive); a full fight between two boxes is
  still being tested.
- There is no RTC chip: the clock survives sleep and reset (saved every 10
  minutes) but must be set again after the battery runs flat.
- A few small labels (HP numbers in battle, party names) are still small on
  the 2" screen.
- The microphone (ES7210) is not used.

## License

The code is MIT, see [LICENSE](LICENSE). The MIT license covers only source
code. It does **not** cover Pokémon names and sprites (© Nintendo / Game Freak /
The Pokémon Company; pixel art from PMD SpriteCollab, CC BY-NC 4.0), which are
used for personal, non-commercial purposes only. This project is not
affiliated with or endorsed by Nintendo, Game Freak, The Pokémon Company or
the XiaoZhi project.

## Credits

- **Quique Tortosa**: original TamaPoke ([socquique/TamaPoke](https://github.com/socquique/TamaPoke))
- **DylanPDao/TamaPoke** fork: v3.x features, regions, gyms, LAN, web installer
- **PMD SpriteCollab** contributors: Pokémon pixel art
- **XiaoZhi ESP32** project and the board vendor: board pinout and LCD init sequence
- [arduino-esp32](https://github.com/espressif/arduino-esp32) and [ESP-IDF](https://github.com/espressif/esp-idf) by Espressif
