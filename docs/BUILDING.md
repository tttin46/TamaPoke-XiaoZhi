# Building from source

## Requirements

- **ESP-IDF v5.5.x** ([installation guide](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32s3/get-started/index.html);
  on Windows the ESP-IDF Installer is the easiest way).
- Python 3 (comes with ESP-IDF).
- The upstream **TamaPoke sprite packs** (`web/sprites-*.pak`), needed only for
  the Pokémon you select.

The `espressif/arduino-esp32` component (~3.3.9) and its dependencies are
downloaded automatically by the ESP-IDF component manager on the first build
(see `main/idf_component.yml`).

## Get the sprite packs

The packs are not stored in this repository. Download
<https://github.com/DylanPDao/TamaPoke> as a ZIP (Code → Download ZIP) and
unzip it **next to** this project:

```
Projects/
├── TamaPoke-main/          <- upstream, contains web/sprites-kanto.pak ...
└── TamaPoke-XiaoZhi/       <- this repository
```

That matches the default menuconfig path `../TamaPoke-main/web`. If you keep
it somewhere else, set **Thu muc chua sprites-\*.pak** in menuconfig to the
`web` folder (absolute, or relative to this project). Only the packs of the
regions you select must exist.

## Get the species cries (optional)

Each Pokémon voices its states with its own cry. The cries are not stored in
this repository either (they are the games' audio). Fetch them once, with
[ffmpeg](https://ffmpeg.org) in your PATH:

```
python tools/fetch_cries.py            # all 809 -> cries/<dex>.wav
python tools/fetch_cries.py --only 1-151
```

Only the species that go into the firmware are packed, so fetching all of them
costs no flash. A species without a cry plays one neutral sound instead, and a
build without `cries/` falls back to that for everyone. The CC0 sound effects
(`sfx/`) are in the repository and need nothing.

## Build and flash

Open an ESP-IDF terminal ("ESP-IDF 5.5 CMD" on Windows, or `. export.sh`):

```
cd TamaPoke-XiaoZhi
idf.py set-target esp32s3
idf.py menuconfig
idf.py build
idf.py -p COM5 erase-flash flash monitor     # first time
idf.py -p COM5 flash monitor                 # later: keeps the save
```

`idf.py flash` writes the bootloader, partition table, app **and** the sprite
image (`build/sprites.bin`) to the `sprites` partition. During the build a
line starting with `mksprites:` reports how many Pokémon went in, which
regions, and the image size against the 11.9 MB partition.

Make a single image for sharing:

```
cd build
python -m esptool --chip esp32s3 merge-bin -o tamapoke-xiaozhi-full.bin @flash_args
```

## menuconfig options

Everything is under **TamaPoke (Xiaozhi 3st)** (menu labels are in
Vietnamese without accents):

### Man hinh (screen)

| Option | Default | Meaning |
|---|---|---|
| `XZ_LCD_SPI_MHZ` | 80 | SPI clock. Drop to 40 if the picture shows noise. |
| `XZ_LCD_MADCTL` | 0xE8 | scan direction. Try 0xA8, 0x68, 0x28 if rotated or mirrored. |

### Cam ung (touch)

`XZ_TOUCH_SWAP_XY`, `XZ_TOUCH_MIRROR_X`, `XZ_TOUCH_MIRROR_Y`: the starting
mapping before calibration. The on-device 4-point calibration overrides
them, so they rarely need changing.

### Pokemon nap vao firmware (sprite)

| Option | Default | Meaning |
|---|---|---|
| `XZ_SPR_PAK_DIR` | `../TamaPoke-main/web` | folder with `sprites-<region>.pak` |
| `XZ_SPR_KANTO` ... `XZ_SPR_ALOLA` | all on | take a whole region |
| `XZ_SPR_LIST` | empty | extra Pokémon: names, dex numbers or ranges, e.g. `pikachu, 1, 4, 7, 147-149, gengar` |
| `XZ_SPR_EVO` | on | add whole evolution lines (recommended) |
| `XZ_SPR_GYMS` | on | add the gym teams of the regions that are present |
| `XZ_SPR_SHINY` | on | add shiny variants |

See [SPRITES.md](SPRITES.md) for the rules and sizes.

### Am thanh (sound)

| Option | Default | Meaning |
|---|---|---|
| `XZ_CRIES` | on | pack each species' cry from `XZ_CRY_DIR` |
| `XZ_CRY_DIR` | `cries` | folder with `<dex>.wav` (tools/fetch_cries.py) |
| `XZ_CRY_RATE` | 12000 | cry sample rate. At 12 kHz all 790 Pokémon + shinies + cries take 10.8 of the 11.9 MB partition; 16000 only fits without shinies or with fewer regions |
| `XZ_SFX` | on | pack the CC0 effect clips |
| `XZ_SFX_DIR` | `sfx` | folder with `<effect>_<n>.wav` |

## Building without internet access to Espressif servers

If `components.espressif.com` is unreachable (corporate proxy, CI sandbox):

```
git clone --depth 1 -b 3.3.9 https://github.com/espressif/arduino-esp32 components/arduino-esp32
export IDF_COMPONENT_MANAGER=0
idf.py build
```

With the component manager off, arduino-esp32's own optional dependencies
(mDNS, Zigbee, RainMaker...) are not fetched. That is fine: the selective
compilation in `sdkconfig.defaults` only builds the Arduino libraries the game
uses (Wire, Preferences, FS, SD_MMC, Network, WiFi).

## Emulator (screenshots)

`tools/emu` builds the real game code against a host version of the board's
296×240 canvas. It is used to check layouts without flashing.

```
sudo apt install g++ zlib1g-dev
bash tools/emu/build.sh
XZ_SPRITES=build/sprites.bin tools/emu/build/tamapoke-emu --shot home --out home.ppm
```

Screen names include `home`, `main`, `egg`, `region`, `starter`, `profile`,
`battle`, `moves`, `menu`, `gallery`, `clock`, `party`, `box`, `btlmenu`,
`btlmoves`, `gyms`, `lanready`, `player`. Options `--lvl N`, `--dex N` and
`--iv N` set the level, species and IVs. Output is a 296×240 PPM. The
emulator only takes screenshots; it does not open a window.
