# Changelog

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
