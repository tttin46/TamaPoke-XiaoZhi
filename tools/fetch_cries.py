#!/usr/bin/env python3
"""[xiaozhi] Tải tiếng kêu của từng loài Pokémon về thư mục cries/ để nạp vào firmware.

Tiếng kêu là của game Pokémon (có bản quyền), nên không nằm trong repo: mỗi người
tự tải về máy mình. Nguồn là thư mục cries công khai của Pokémon Showdown.
Cần ffmpeg trong PATH để đổi .mp3/.ogg sang WAV.

  python3 tools/fetch_cries.py                 # cả 809 loài -> cries/<dex>.wav
  python3 tools/fetch_cries.py --only 1-151    # chỉ một khoảng

Build chỉ nạp tiếng kêu của những loài đã chọn trong menuconfig (mục
"Pokemon nap vao firmware"), nên tải dư không tốn flash."""
import argparse
import os
import re
import shutil
import subprocess
import sys
import time
import urllib.request

BASE = 'https://play.pokemonshowdown.com/audio/cries/'
FIX = {'NIDORAN H': 'nidoranf', 'NIDORAN F': 'nidoranf', 'NIDORAN M': 'nidoranm'}


def names(dex_h):
    out = {}
    for line in open(dex_h, encoding='utf-8'):
        m = re.match(r'\s*\{\s*"([^"]*)".*//\s*(\d+)', line)
        if m and int(m.group(2)) > 0:
            out[int(m.group(2))] = m.group(1)
    return out


def showdown_id(name):
    return FIX.get(name) or re.sub(r'[^a-z0-9]', '', name.lower().replace('é', 'e'))


def get(url, path):
    for t in range(4):
        try:
            req = urllib.request.Request(url, headers={'User-Agent': 'tamapoke-fetch-cries'})
            with urllib.request.urlopen(req, timeout=20) as r:
                data = r.read()
            with open(path, 'wb') as f:
                f.write(data)
            return True
        except Exception as e:
            if getattr(e, 'code', 0) == 404:
                return False
            time.sleep(1 + 2 * t)
    return False


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=os.path.join(here, '..', 'cries'))
    ap.add_argument('--dex-h', default=os.path.join(here, '..', 'main', 'game', 'dex.h'))
    ap.add_argument('--only', default='', help='ví dụ 1-151,175,252-386')
    a = ap.parse_args()
    if not shutil.which('ffmpeg'):
        sys.exit('fetch_cries: cần cài ffmpeg (https://ffmpeg.org) và có trong PATH')
    nm = names(a.dex_h)
    want = sorted(nm)
    if a.only:
        sel = set()
        for part in a.only.split(','):
            lo, _, hi = part.partition('-')
            sel.update(range(int(lo), int(hi or lo) + 1))
        want = [d for d in want if d in sel]
    src = os.path.join(a.out, 'src')
    os.makedirs(src, exist_ok=True)
    ok, miss = 0, []
    for d in want:
        wav = os.path.join(a.out, f'{d}.wav')
        if os.path.isfile(wav):
            ok += 1
            continue
        sid = showdown_id(nm[d])
        got = None
        for ext in ('mp3', 'ogg'):
            p = os.path.join(src, f'{sid}.{ext}')
            if os.path.isfile(p) or get(BASE + f'{sid}.{ext}', p):
                got = p
                break
        if not got:
            miss.append(f'{d} {sid}')
            continue
        subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-i', got, '-ac', '1', '-ar', '16000',
                        '-c:a', 'pcm_s16le', wav], check=True)
        ok += 1
        print(f'\r{ok}/{len(want)} {nm[d]:12s}', end='', flush=True)
    print(f'\nfetch_cries: {ok}/{len(want)} loài trong {os.path.abspath(a.out)}')
    if miss:
        print('không tải được:', ', '.join(miss))


if __name__ == '__main__':
    main()
