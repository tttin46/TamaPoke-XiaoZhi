# Pokémon sprites in flash

Upstream TamaPoke reads its Pokémon art from a microSD card (`/mons/pNNN.bin`,
`/mons/psNNN.bin` for shinies, and `thumbs.bin` for the Pokédex). The XiaoZhi
box has no card slot, so this port puts the files you choose into a flash
partition at build time.

## Choosing what goes in

`idf.py menuconfig` → **TamaPoke (Xiaozhi 3st)** → **Pokemon nap vao firmware (sprite)**.

The selection is built from:

1. **Whole regions** that are switched on: Kanto (1-151), Johto (152-251),
   Hoenn (252-386), Sinnoh (387-493), Unova (494-649), Kalos (650-721),
   Alola (722-809).
2. **The free list** `XZ_SPR_LIST`: names (as in the game's Pokédex, case
   insensitive), dex numbers, or ranges, separated by commas.
   Example: `pikachu, 1, 4, 7, 147-149, gengar`.
3. **Always added:** the three starters of every region that has at least one
   chosen Pokémon (the game needs them to start a new save).
4. `XZ_SPR_EVO` adds every member of the evolution lines of what is chosen,
   including all Eevee branches. Leave it on: otherwise a Pokémon can evolve
   into a species with no picture.
5. `XZ_SPR_GYMS` adds the teams of the gym leaders, Elite 4 and champions of
   the regions that are present.
6. `XZ_SPR_SHINY` adds the shiny variant of each chosen Pokémon. Without it, a
   shiny is drawn with its normal colours.

Example: a small "Kanto starters + Pikachu" build: switch off every region,
set the list to `1, 4, 7, 25`, keep EVO and SHINY on, switch GYMS off.
Result: 21 Pokémon (the starter lines of Kanto, plus the Pikachu line and the
cross-region relatives that evolution lines pull in), 0.31 MB.

Evolution lines and gym teams cross regions (Pichu is Johto, Kanto's gym
leaders use some later species...), so the `mksprites:` line in the build log
may list more regions than you switched on. That is expected.

## How the game behaves with a partial set

- A **region is playable** only if its three starters are in flash; other
  regions show as locked on the region screen.
- **Eggs** only hatch Pokémon that have a picture in flash.
- The **Pokédex** still lists every species; ones without art in flash are
  shown without a picture.
- Upstream has no art at all for 19 species (mostly Unova and Alola, such as
  #514, #516, #732); they look the same as on the original hardware. The build
  log lists them.

## Sizes

Sprites are palette images with a lot of transparency and compress about 35×
with zlib.

| Selection | Image size |
|---|---|
| all 7 regions (790) + shinies (release build) | 6.26 MB |
| all 7 regions, no shinies | 3.21 MB |
| Kanto only, with evolution lines and shinies, no gyms | 1.51 MB (179 Pokémon) |
| list `1, 4, 7, 25`, evolution lines and shinies, no gyms | 0.31 MB (21 Pokémon) |

The partition is 11.9 MB (`0x420000`, size `0xBE0000`). The build stops with
a clear message if the selection does not fit.

## Where the data comes from

`tools/mksprites.py` reads upstream's per-region packs
`web/sprites-<region>.pak` (the same packs the upstream web installer copies
to the SD card). They must be present for the regions and species you pick;
see [BUILDING.md](BUILDING.md#get-the-sprite-packs).

## Image format (XZSP)

Little-endian:

```
char[4]  "XZSP"
u16      version (1)
u16      count
count × { u16 key, u16 flags, u32 offset, u32 clen, u32 ulen }   sorted by key
...      zlib streams
```

`key` is the dex number (1..999), `+0x8000` for the shiny variant, and
`0xFFFF` for `thumbs.bin`.

## Loading on the device

[`main/port/xz_sprites.cpp`](../main/port/xz_sprites.cpp) reads the index from
the `sprites` partition at boot, and decompresses one entry at a time into
PSRAM with the ESP32-S3 ROM `tinfl` inflater when the game asks for it.
[`main/game/sdmon.cpp`](../main/game/sdmon.cpp) calls it in place of the SD
card reads (edits marked `[xiaozhi]`), so the rest of the game sees the same
data as on the original hardware.

The emulator uses the same code with `XZ_SPRITES=path/to/sprites.bin`.
