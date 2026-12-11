# Flashing

Release files (from the [Releases](https://github.com/tttin46/TamaPoke-XiaoZhi/releases) page):

| File | Address | Use |
|---|---|---|
| `tamapoke-xiaozhi-v1.0-full.bin` | `0x0` | everything in one image: first install |
| `bootloader.bin` | `0x0` | first install only |
| `partition-table.bin` | `0x8000` | first install only |
| `tamapoke_xiaozhi.bin` | `0x20000` | the game (app) |
| `sprites.bin` | `0x420000` | Pokémon sprites (all 790 + shinies in the release) |

## First install

The board ships with the XiaoZhi AI firmware, whose partition table is
different. The first install must **erase the whole flash** and write the full
image.

### In the browser

1. Use Chrome or Edge on a desktop computer and a USB-C **data** cable.
2. If the box does not show up as a serial port, put it in download mode:
   hold **BOOT**, press reset or replug the cable, release BOOT.
3. Open <https://espressif.github.io/esptool-js/>, baud rate 460800,
   **Connect**, choose the port.
4. **Erase Flash**, wait for it to finish.
5. Flash Address `0x0`, file `tamapoke-xiaozhi-v1.0-full.bin`, **Program**.
6. Reset or replug.

### With esptool

```
pip install esptool
esptool --chip esp32s3 -p COM5 -b 460800 erase-flash
esptool --chip esp32s3 -p COM5 -b 460800 write-flash 0x0 tamapoke-xiaozhi-v1.0-full.bin
```

(`/dev/ttyACM0` on Linux, `/dev/cu.usbmodem*` on macOS.)

On first boot you get the touch calibration screen, then region and starter
selection.

## Update without losing the save

The save game, settings, clock and touch calibration live in the `nvs`
partition. Do **not** erase, and write only the app and, if it changed, the
sprite image:

```
esptool --chip esp32s3 -p COM5 -b 460800 write-flash \
    0x20000 tamapoke_xiaozhi.bin \
    0x420000 sprites.bin
```

In esptool-js, add two rows (`0x20000` and `0x420000`) and **do not** click
Erase Flash.

If you built the firmware yourself, `idf.py -p COM5 flash` does the same
thing (it never erases unless you ask with `erase-flash`).

## Back up and restore a save over USB

Open a serial terminal at 115200 (the ESP-IDF monitor, PuTTY, the Arduino
serial monitor...) and type:

- `EXPORT`: prints the whole save as a block of `IMPORT ...` lines. Copy the
  block to a text file.
- To restore, paste the whole block back into the terminal. The last, empty
  `IMPORT` line commits it.

This also works for moving a Pokémon to another box, or keeping a save across
a full erase.

## Going back to XiaoZhi

Flash the board's original XiaoZhi firmware image the same way (erase first,
then write it at `0x0`). The XiaoZhi project publishes its images on its
GitHub releases page; use the one made for this board (2.0" 3st / D-Solution).
