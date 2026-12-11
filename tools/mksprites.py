#!/usr/bin/env python3
"""Đóng gói sprite Pokémon vào ảnh phân vùng flash "sprites" (board Xiaozhi 3st).

Bản gốc đọc sprite từ thẻ SD (/mons/pNNN.bin, psNNN.bin, thumbs.bin); board này
không có khe thẻ nên các file đó được lấy từ các gói sprites-<vùng>.pak của
TamaPoke (thư mục web/), nén zlib từng file và ghi vào một ảnh duy nhất.
Dữ liệu sprite là ảnh chỉ số màu nhiều ô trong suốt nên nén được ~35 lần.

Định dạng ảnh XZSP (little-endian):
  char[4] "XZSP", u16 version (1), u16 count
  count x { u16 key, u16 flags, u32 offset, u32 clen, u32 ulen }   (sắp theo key)
     key = số dex (1..999), +0x8000 nếu là bản shiny, 0xFFFF = thumbs.bin
  ...dữ liệu zlib...

Chọn Pokémon (do menuconfig truyền vào qua CMake):
  --regions kanto,johto | all | ""    các vùng lấy trọn
  --list "1,4,7,pikachu,25-30"        thêm từng con (số dex, tên, hoặc khoảng)
  --evo 1        kèm cả dòng tiến hoá (để pet tiến hoá không bị mất hình)
  --gyms 1       kèm đội hình gym của các vùng có Pokémon được chọn
  --shiny 1      kèm bản shiny
Các Pokémon khởi đầu của mỗi vùng có mặt luôn được thêm (game cần để bắt đầu).
"""
import argparse
import glob
import os
import re
import struct
import sys
import zlib


def parse_dex(dex_h):
    src = open(dex_h, encoding='utf-8').read()
    body = src[src.index('DEX_TBL[DEX_COUNT + 1] = {'):]
    body = body[:body.index('\n};')]
    names, evo = [], []
    for m in re.finditer(r'^\s*\{ "([^"]*)", (\d+), ', body, re.M):
        names.append(m.group(1))
        evo.append(int(m.group(2)))
    eevee = [int(x) for x in re.search(r'EEVEE_EVOS\[[^\]]*\] = \{([^}]*)\}', src).group(1).split(',')]
    regions = []
    for m in re.finditer(r'\{ "([A-Z]+)", (\d+), (\d+), REGION_START_(\w+), \d+ \}', src):
        if m.group(1) == 'ALL':
            continue
        st = re.search(r'REGION_START_%s\[\] = \{([^}]*)\}' % m.group(4), src).group(1)
        regions.append((m.group(1).lower(), int(m.group(2)), int(m.group(3)),
                        [int(x) for x in st.split(',')]))
    return names, evo, eevee, regions


def parse_gyms(trainers_h):
    src = open(trainers_h, encoding='utf-8').read()
    out = {}
    for m in re.finditer(r'TRAINERS_([A-Z]+)\[TRAINER_COUNT\] = \{(.*?)\n\};', src, re.S):
        out[m.group(1).lower()] = {int(a) for a, _ in re.findall(r'\{(\d+),(\d+)\}', m.group(2))}
    return out


def read_pak(path):
    d = open(path, 'rb').read()
    if d[:4] != b'TPAK':
        raise SystemExit(f'{path}: không phải file TPAK')
    n = struct.unpack_from('<H', d, 4)[0]
    p, idx = 6, []
    for _ in range(n):
        ln = d[p]; p += 1
        name = d[p:p + ln].decode(); p += ln
        sz = struct.unpack_from('<I', d, p)[0]; p += 4
        idx.append((name, sz))
    files = {}
    for name, sz in idx:
        files[os.path.basename(name)] = d[p:p + sz]
        p += sz
    return files


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--pak-dir', required=True)
    ap.add_argument('--sfx', default='')      # [xiaozhi] effect clips (sfx/, tools/mkvoices.py)
    ap.add_argument('--cries', default='')    # [xiaozhi] per-species cries (cries/, tools/fetch_cries.py)
    ap.add_argument('--cry-rate', type=int, default=12000)
    ap.add_argument('--game', required=True, help='thư mục main/game (dex.h, trainers.h)')
    ap.add_argument('--out', required=True)
    ap.add_argument('--size', type=lambda s: int(s, 0), default=0xBE0000)
    ap.add_argument('--regions', default='all')
    ap.add_argument('--list', default='')
    ap.add_argument('--evo', type=int, default=1)
    ap.add_argument('--gyms', type=int, default=1)
    ap.add_argument('--shiny', type=int, default=1)
    a = ap.parse_args()

    names, evo, eevee, regions = parse_dex(os.path.join(a.game, 'dex.h'))
    gyms = parse_gyms(os.path.join(a.game, 'trainers.h'))
    by_name = {n.upper().replace(' ', ''): i for i, n in enumerate(names) if i}
    dex_count = len(names) - 1

    def region_of(d):
        for r in regions:
            if r[1] <= d <= r[2]:
                return r
        return None

    want = set()
    regs = [x.strip().lower() for x in a.regions.replace(';', ',').split(',') if x.strip()]
    for r in regions:
        if 'all' in regs or r[0] in regs:
            want |= set(range(r[1], r[2] + 1))
    for tok in re.split(r'[,\s;]+', a.list.strip()):
        if not tok:
            continue
        m = re.fullmatch(r'(\d+)-(\d+)', tok)
        if m:
            want |= set(range(int(m.group(1)), int(m.group(2)) + 1))
        elif tok.isdigit():
            want.add(int(tok))
        elif tok.upper().replace(' ', '') in by_name:
            want.add(by_name[tok.upper().replace(' ', '')])
        else:
            raise SystemExit(f'mksprites: không biết Pokémon "{tok}" trong danh sách')
    want = {d for d in want if 1 <= d <= dex_count}
    if not want:
        raise SystemExit('mksprites: chưa chọn Pokémon nào (menuconfig > TamaPoke > Sprite)')

    present = {region_of(d)[0] for d in want if region_of(d)}
    for r in regions:                     # khởi đầu của mỗi vùng có mặt
        if r[0] in present:
            want |= set(r[3])
    if a.gyms:
        for r in present:
            want |= gyms.get(r, set())
    if a.evo:                             # cả dòng tiến hoá, hai chiều
        pre = {}
        for i, e in enumerate(evo):
            if e:
                pre.setdefault(e, []).append(i)
        for e in eevee:
            pre.setdefault(e, []).append(133)
        changed = True
        while changed:
            changed = False
            for d in list(want):
                nxt = [evo[d]] if evo[d] else []
                if d == 133:
                    nxt += eevee
                for x in nxt + pre.get(d, []):
                    if 1 <= x <= dex_count and x not in want:
                        want.add(x); changed = True

    # nạp các gói
    files = {}
    paks = sorted(glob.glob(os.path.join(a.pak_dir, 'sprites-*.pak')))
    have = {os.path.basename(p)[8:-4] for p in paks}
    need = {region_of(d)[0] for d in want if region_of(d)}
    missing = need - have
    if missing:
        raise SystemExit(f'mksprites: thiếu gói {", ".join(sorted("sprites-%s.pak" % m for m in missing))} '
                         f'trong {a.pak_dir}')
    for p in paks:
        if os.path.basename(p)[8:-4] in need:
            files.update(read_pak(p))

    entries = []
    noart = []
    for d in sorted(want):
        nb = files.get('p%03d.bin' % d)
        if nb is None:
            noart.append(d)
            continue
        entries.append((d, nb))
        if a.shiny:
            sb = files.get('ps%03d.bin' % d)
            if sb is not None:
                entries.append((0x8000 | d, sb))
    if 'thumbs.bin' in files:
        entries.append((0xFFFF, files['thumbs.bin']))
    nsfx = ncry = 0
    if (a.sfx and os.path.isdir(a.sfx)) or (a.cries and os.path.isdir(a.cries)):
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import mkvoices
        if a.sfx and os.path.isdir(a.sfx):
            v = mkvoices.load_sfx(a.sfx)
            entries += v
            nsfx = len(v)
        if a.cries and os.path.isdir(a.cries):
            v = mkvoices.load_cries(a.cries, [k for k, _ in entries if k < 0x8000], a.cry_rate)
            entries += v
            ncry = len(v)

    entries.sort(key=lambda e: e[0])
    hdr = 8 + 16 * len(entries)
    blobs, off = [], hdr
    table = b''
    for key, raw in entries:
        c = zlib.compress(raw, 9)
        table += struct.pack('<HHIII', key, 0, off, len(c), len(raw))
        blobs.append(c)
        off += len(c)
    img = b'XZSP' + struct.pack('<HH', 1, len(entries)) + table + b''.join(blobs)
    if len(img) > a.size:
        raise SystemExit(f'mksprites: ảnh sprite {len(img) / 1048576:.2f} MB vượt phân vùng '
                         f'{a.size / 1048576:.2f} MB -- bỏ bớt vùng, tắt shiny, hạ XZ_CRY_RATE hoặc tắt XZ_CRIES')
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, 'wb') as f:
        f.write(img)
    nmon = sum(1 for k, _ in entries if k < 0x8000)
    print(f'mksprites: {nmon} Pokémon ({", ".join(sorted(need))}), '
          f'shiny={"có" if a.shiny else "không"}, {len(img) / 1048576:.2f} MB / '
          f'{a.size / 1048576:.2f} MB' + (f'; {nsfx} hiệu ứng' if nsfx else '') + (f'; {ncry} tiếng kêu' if ncry else '')
          + (f'; không có hình: {noart}' if noart else ''))


if __name__ == '__main__':
    main()
