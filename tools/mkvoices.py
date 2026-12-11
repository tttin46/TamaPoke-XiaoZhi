#!/usr/bin/env python3
"""[xiaozhi] Pack sounds for the "sprites" partition.

Effects: a folder of 16-bit PCM WAV files named <effect>_<n>.wav (n = 1..16),
effect names in SFX_NAMES (sfx/ in the repo, made by tools/sfx/make_sfx.py).
Key 0xE000 | id << 4 | variant; one variant is picked at random each time.

Cries: a folder of <dex>.wav, one per species (tools/fetch_cries.py; not in
the repo). Key 0xC000 | dex. Only species that are in the build are packed.

Any sample rate, mono or stereo: mixed to mono, resampled (pure Python, no
extra packages), trimmed of silence, normalised, then stored as an "XZV1"
IMA-ADPCM clip (4 bits per sample) whose header carries its sample rate.

  python3 tools/mkvoices.py sfx/          # just report what would be packed
"""
import array
import glob
import os
import re
import struct
import sys
import wave

# Effect names, in the order of enum Sfx in main/game/audio.h (index = id).
SFX_NAMES = ['tap', 'eat', 'play', 'heart', 'hatch', 'evolve', 'medal', 'deny', 'bye',
             'level', 'hit', 'beam', 'status', 'super', 'faint', 'victory',
             'back', 'swipe', 'bath', 'light', 'miss', 'punch', 'eggtap', 'neutral',
             'hungry', 'bored', 'yawn', 'dirty', 'alarm', 'evoready', 'egg', 'lullaby', 'morning']
SFX_KEY = 0xE000      # | id << 4 | variant
CRY_KEY = 0xC000      # | dex
RATE = 16000
MAX_SECONDS = 2.5

IDX_TAB = [-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8]
STEP_TAB = [
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
    50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230,
    253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
    1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327,
    3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442,
    11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767]


def read_wav(path, rate=None):
    rate_out = rate or RATE
    w = wave.open(path, 'rb')
    if w.getsampwidth() != 2:
        raise SystemExit(f'mkvoices: {path}: cần WAV 16-bit PCM')
    ch, rate, n = w.getnchannels(), w.getframerate(), w.getnframes()
    a = array.array('h', w.readframes(n))
    if sys.byteorder == 'big':
        a.byteswap()
    if ch > 1:
        a = [sum(a[i:i + ch]) // ch for i in range(0, len(a), ch)]
    s = [float(x) for x in a]
    if rate != rate_out:                            # linear resample
        out, step, pos = [], rate / rate_out, 0.0
        while pos < len(s) - 1:
            i = int(pos); f = pos - i
            out.append(s[i] * (1 - f) + s[i + 1] * f)
            pos += step
        s = out
    return s


def tidy(s, max_s=MAX_SECONDS, rate=RATE):
    peak = max((abs(x) for x in s), default=0)
    if peak < 1:
        return []
    thr = peak * 0.03                               # trim silence at both ends
    a = next(i for i, x in enumerate(s) if abs(x) > thr)
    b = len(s) - next(i for i, x in enumerate(reversed(s)) if abs(x) > thr)
    s = s[max(0, a - 80):min(len(s), b + 400)][:int(max_s * rate)]
    g = 29000.0 / peak                              # normalise to about -1 dBFS
    s = [x * g for x in s]
    for i in range(min(48, len(s))):               # 3 ms fades: no clicks
        s[i] *= i / 48
        s[-1 - i] *= i / 48
    return [max(-32768, min(32767, int(round(x)))) for x in s]


def adpcm(pcm, rate=RATE):
    pred, idx = pcm[0] if pcm else 0, 0
    head = struct.pack('<4sHHIhBB', b'XZV1', rate, 0, len(pcm), pred, idx, 0)
    out = bytearray()
    nib_lo = None
    for x in pcm:
        step = STEP_TAB[idx]
        diff = x - pred
        code = 0
        if diff < 0:
            code = 8; diff = -diff
        d = step >> 3
        if diff >= step: code |= 4; diff -= step; d += step
        if diff >= step >> 1: code |= 2; diff -= step >> 1; d += step >> 1
        if diff >= step >> 2: code |= 1; d += step >> 2
        pred = pred - d if code & 8 else pred + d
        pred = max(-32768, min(32767, pred))
        idx = max(0, min(88, idx + IDX_TAB[code]))
        if nib_lo is None:
            nib_lo = code
        else:
            out.append(nib_lo | (code << 4)); nib_lo = None
    if nib_lo is not None:
        out.append(nib_lo)
    return head + bytes(out)


def load_sfx(folder):
    """[(key, clip bytes)] for every <effect>_<n>.wav in folder."""
    found = {}
    for path in sorted(glob.glob(os.path.join(folder, '*.wav'))):
        m = re.fullmatch(r'([a-z]+)_(\d+)\.wav', os.path.basename(path))
        if not m or m.group(1) not in SFX_NAMES:
            print(f'mkvoices: bỏ qua {os.path.basename(path)} (tên phải là <hiệu ứng>_<số>.wav)')
            continue
        pcm = tidy(read_wav(path))
        if pcm:
            found.setdefault(SFX_NAMES.index(m.group(1)), []).append((int(m.group(2)), adpcm(pcm)))
    out = []                      # variants numbered from 0 without gaps, at most 16
    for sid, clips in found.items():
        for i, (_, b) in enumerate(sorted(clips)[:16]):
            out.append((SFX_KEY | sid << 4 | i, b))
    return sorted(out)


def load_cries(folder, dexes, rate=12000):
    """[(key, clip bytes)] for the species in dexes that have <dex>.wav in folder."""
    out = []
    for d in sorted(dexes):
        path = os.path.join(folder, f'{d}.wav')
        if os.path.isfile(path):
            pcm = tidy(read_wav(path, rate), 3.0, rate)
            if pcm:
                out.append((CRY_KEY | d, adpcm(pcm, rate)))
    return out


if __name__ == '__main__':
    v = load_sfx(sys.argv[1] if len(sys.argv) > 1 else 'sfx')
    for k, b in v:
        print(f'{SFX_NAMES[(k >> 4) & 0xFF]:9s} #{(k & 0xF) + 1}: {len(b) - 16} B, '
              f'{(len(b) - 16) * 2 / RATE:.2f} s')
    print(f'{len(v)} đoạn, {sum(len(b) for _, b in v) / 1024:.0f} KB')
