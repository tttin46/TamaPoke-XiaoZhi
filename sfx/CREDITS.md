# Sound effects: credits

Every clip in this folder is derived from two CC0 (public domain) packs on
OpenGameArt:

- **80 CC0 creature SFX** - <https://opengameart.org/content/80-cc0-creature-sfx>
- **Baby animals sounds pack** - <https://opengameart.org/content/baby-animals-sounds-pack>

The clips were cut, joined and pitch-shifted by `tools/sfx/make_sfx.py` (the
recipe for each effect is in that script). They stay CC0: use them freely.

File names are `<effect>_<n>.wav`; the effect names and their order are
`SFX_NAMES` in `tools/mkvoices.py`, which follows `enum Sfx` in
`main/game/audio.h`. When an effect has several files the firmware picks one
at random each time.

Species cries are NOT in this folder: see `tools/fetch_cries.py`.
