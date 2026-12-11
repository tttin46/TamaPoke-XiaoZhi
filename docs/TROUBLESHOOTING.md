# Troubleshooting

## The computer does not see the box

- Use a USB-C **data** cable (many charge-only cables have no data lines).
- Enter download mode: hold **BOOT**, press reset or replug, release BOOT.
- On Windows the port shows up as "USB Serial Device (COMx)" or
  "USB JTAG/serial debug unit"; no driver is needed on Windows 10/11.

## Screen

| Symptom | Fix |
|---|---|
| Picture rotated or mirrored | menuconfig → Man hinh → `XZ_LCD_MADCTL`: try `0xA8`, `0x68`, `0x28` |
| Noise, tearing, wrong colours in stripes | menuconfig → Man hinh → SPI 40 MHz |
| Black screen, backlight on | the flash was not erased before the first install: erase and flash the full image again |
| Screen off | press BOOT once (BOOT toggles the screen) |

## Touch

- **Taps land in the wrong place:** redo the calibration. Hold **VOL-** while
  powering on or resetting, or type `TOUCHCAL` in a serial terminal. Tap the
  centre of each `+` precisely.
- `TOUCHLOG` toggles printing of raw touch coordinates.

## Sound

- Press VOL+ a few times: the level (0 to 10) is shown on screen. 0 is mute.
- `BTN` in the serial terminal prints the state of the three buttons and the
  current volume, to check that the buttons are read.

## Clock

There is no RTC chip on this board. The time keeps running through sleep and
reset and is saved every 10 minutes. After the battery has been completely
flat, the box restores the last saved time; set the correct time again in
the clock screen (swipe down).

## Pokémon show as "?" or a region is locked

The firmware was built without those sprites. Rebuild with the region or
Pokémon selected in menuconfig (see [SPRITES.md](SPRITES.md)) and flash the
new `sprites.bin` at `0x420000` (keeps the save).

## Build errors

| Message | Cause |
|---|---|
| `mksprites: thiếu gói sprites-<region>.pak` | the upstream sprite pack for that region is missing; check `XZ_SPR_PAK_DIR` |
| `mksprites: không biết Pokémon "..."` | a name in `XZ_SPR_LIST` is not in the Pokédex; use the dex number |
| `mksprites: ảnh sprite ... vượt phân vùng` | the selection is larger than 11.9 MB; turn off shinies or some regions |
| component download fails | see [BUILDING.md](BUILDING.md#building-without-internet-access-to-espressif-servers) |

## Serial console

115200 baud on the USB port. Useful commands (upstream debug commands plus
the port's own):

| Command | Effect |
|---|---|
| `STATS` | print the pet's stats |
| `HEALTH` | uptime and free heap |
| `EXPORT` / `IMPORT ...` | back up / restore the save (see [FLASHING.md](FLASHING.md#back-up-and-restore-a-save-over-usb)) |
| `TIME <epoch>` | set the clock (Unix time) |
| `TOUCHCAL` | run touch calibration |
| `TOUCHLOG` | toggle raw touch logging |
| `BTN` | buttons and volume state |
| `WIPE` | **erase the save** and start a new game |

Upstream also has testing commands (`LVL`, `EGG`, `BATTLE`, `SHINY`...) that
change the game; use them only if you do not mind spoiling your save.
