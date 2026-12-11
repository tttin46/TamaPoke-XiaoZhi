# Hardware

Target: **OSTB XiaoZhi 3st / D-Solution 2.0" 2-mic box** ("XiaoZhi AI Box").

## Retail product: Loa AI DS-02 (Vietnam)

<img src="images/loa-ai-ds-02.jpg" width="420" alt="Loa AI DS-02">

*Loa AI DS-02 as sold in Vietnam (seller's spec sheet).*

In Vietnam this board is sold as the **"Loa Chatbot AI DS-02"** (AI speaker
DS-02), a small desk box with a clock face, running the XiaoZhi assistant out
of the box. Seller specifications:

| | DS-02 |
|---|---|
| Size | 48 × 40 × 25 mm |
| Screen | 2" touch LCD (296×240 in this firmware) |
| Chip | ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM) |
| Battery | 600 mAh |
| Connectivity | Wi-Fi, USB-C (power, charging, flashing) |
| Stock features | XiaoZhi AI voice chat, clock |
| Colours | red, white, blue, yellow, black |

Physical controls: the BOOT button and the two volume buttons on the side.
Other "XiaoZhi" boxes on the market may look alike but use different screens
or pins; check that yours shows "OSTB XiaoZhi 3st" / "D-Solution 2.0"" in its
XiaoZhi firmware or has the ESP32-S3 N16R8 + 2" LCD listed above before
flashing.

## Board
Pins come from the board's XiaoZhi ESP32 firmware configuration and are
collected in [`main/port/pin_config.h`](../main/port/pin_config.h). Macro
names match upstream TamaPoke's `pin_config.h`, so the game code did not
need to change.

## Chip

| | |
|---|---|
| MCU | ESP32-S3, dual core 240 MHz |
| Flash | 16 MB, QIO |
| PSRAM | 8 MB octal, 80 MHz (used for decompressed sprites and large buffers) |
| USB | native USB-Serial/JTAG; the game's `Serial` goes to it (115200) |

## Pins

| Function | GPIO | Notes |
|---|---|---|
| LCD SCLK | 9 | SPI, 80 MHz by default |
| LCD MOSI | 10 | |
| LCD DC | 8 | |
| LCD CS | 14 | |
| LCD RESET | 18 | |
| LCD backlight | 13 | PWM |
| I2C SDA | 12 | shared: touch CST816S, ES8311, ES7210 |
| I2C SCL | 11 | |
| Touch INT / RESET | not connected | touch is polled |
| I2S MCLK | 5 | |
| I2S BCLK | 15 | |
| I2S WS | 16 | |
| I2S DOUT (to ES8311) | 6 | |
| I2S DIN (from ES7210) | 7 | unused |
| Speaker amp enable | 4 | NS4150, high = on |
| Battery ADC | 17 | ADC2, through a divider |
| Charging | 47 | low = charging |
| BOOT button | 0 | screen on/off |
| VOL+ | 40 | |
| VOL- | 39 | |
| LED | 48 | |

## Display

- Controller NV3030B / NV3023, 240×296 native, used in landscape as 296×240.
- `MADCTL = 0xE8` (swap XY, mirror X and Y, BGR), column offset 24.
- The visible glass has **rounded corners** (about 30 px radius). The layout
  keeps buttons, the battery gauge and text out of the corners.
- The init command sequence is the one the XiaoZhi firmware sends
  ([`main/port/xz_display.cpp`](../main/port/xz_display.cpp)).

If a different panel batch shows a mirrored or rotated picture, change
`MADCTL` in menuconfig (try `0xA8`, `0x68`, `0x28`).

## Touch

CST816S at I2C address 0x15, single touch, no interrupt line. The raw axes do
not match the screen, so the firmware runs a **4-point calibration** on first
boot and stores the result in NVS (namespace `xztouch`). Calibrate again by
holding VOL- while powering on, or with the serial command `TOUCHCAL`.

## Audio

ES8311 DAC over I2S (standard Philips format, TX only) into an NS4150
amplifier. Volume steps 0 to 10 map to the ES8311 DAC volume register
(`0x32`), so the game's synthesiser always runs at full resolution. The
ES7210 microphone ADC is not used.

## What this board does not have

| Upstream part | Replacement in this port |
|---|---|
| microSD card (sprites) | sprites packed into a 11.9 MB flash partition |
| AXP2101 PMU (battery %, PWR key) | ADC battery reading with the XiaoZhi voltage table; BOOT key |
| PCF85063 RTC | ESP32-S3 system clock (keeps running through deep sleep and soft reset), saved to NVS every 10 minutes |
| QMI8658 IMU | not needed by the game |

## Partition table

[`partitions.csv`](../partitions.csv), 16 MB flash:

| Name | Type | Offset | Size | Contents |
|---|---|---|---|---|
| nvs | data/nvs | 0x9000 | 84 KB | save game, settings, touch calibration, clock |
| phy_init | data/phy | 0x1E000 | 4 KB | RF calibration |
| factory | app | 0x20000 | 4 MB | firmware (about 1.7 MB used) |
| sprites | data/0x40 | 0x420000 | 11.9 MB | XZSP sprite image (see [SPRITES.md](SPRITES.md)) |

There is no OTA partition: updates are done over USB.
