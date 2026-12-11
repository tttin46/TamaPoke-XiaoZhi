#!/bin/bash
# Emulator chụp màn hình cho bản Xiaozhi: chạy code game thật + canvas 296x240
# của board, ghi ảnh đúng như màn thật hiển thị.
#
#   bash tools/emu/build.sh
#   tools/emu/tamapoke-emu --shot main --out main.ppm
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
G="$ROOT/main/game"; P="$ROOT/main/port"
OUT="${BUILD_DIR:-$HERE/build}"; mkdir -p "$OUT"
python3 "$ROOT/tools/mksketch.py" "$G/TamaPoke.ino" "$OUT"
SDLFLAGS=""
if command -v sdl2-config >/dev/null 2>&1; then SDLFLAGS="$(sdl2-config --cflags --libs)"; fi
g++ -std=c++17 -O1 -w -I"$HERE" -I"$P" -I"$G" -I"$OUT" \
  -o "$OUT/tamapoke-emu" \
  "$OUT/sketch.cpp" "$G/gbsynth.cpp" "$G/pet.cpp" "$G/i18n.cpp" "$G/party.cpp" \
  "$G/battle.cpp" "$G/link.cpp" "$G/save.cpp" \
  "$HERE/wavout.cpp" "$HERE/host_impl.cpp" "$HERE/clock.cpp" "$HERE/main_sdl.cpp" \
  "$HERE/xz_display_host.cpp" "$P/glcdfont.cpp" "$P/font35.cpp" "$P/xz_sprites.cpp" "$P/xz_care.cpp" "$P/xz_sfx.cpp" "$P/xz_voice.cpp" $SDLFLAGS -lz
echo "built: $OUT/tamapoke-emu"
