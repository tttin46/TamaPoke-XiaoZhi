#!/usr/bin/env python3
"""[xiaozhi] Tạo bộ hiệu ứng âm thanh (sfx/<tên>_<n>.wav) từ hai gói CC0 trên OpenGameArt:
  - "80 CC0 creature SFX"   https://opengameart.org/content/80-cc0-creature-sfx
  - "Baby animals sounds"   https://opengameart.org/content/baby-animals-sounds-pack
Thư mục sfx/ đã có sẵn trong repo; chỉ chạy lại script này khi muốn đổi công thức.
Cách dùng: giải nén cả hai gói (file .ogg) vào một thư mục, đổi sang WAV 16 kHz mono:
  for f in src/*.ogg; do ffmpeg -i "$f" -ac 1 -ar 16000 "wav/$(basename "$f" .ogg).wav"; done
  python3 tools/sfx/make_sfx.py wav/ sfx/
Mỗi đoạn = chuỗi âm tiết (file nguồn, cao độ đầu, cao độ cuối, nghỉ sau ms, âm lượng).
Cao độ là hệ số tốc độ phát (1.0 = gốc; >1 cao và nhanh hơn). Cao độ đầu khác cuối
= giọng lướt lên (vui) hoặc xuống (buồn, mệt). Tên đoạn = tên hiệu ứng trong
tools/mkvoices.py (SFX_NAMES, cùng thứ tự enum Sfx trong main/game/audio.h)."""
import os, struct, sys, wave

R = 16000
RECIPES = {
 'tap':     [[('misc_03', 1.3, 1.3, 0, .8)], [('misc_07', 1.2, 1.2, 0, .8)], [('weird_04', 1.4, 1.4, 0, .7)]],
 'eat':     [[('eat_01', 1.0, 1.0, 0, 1)], [('eat_02', 1.0, 1.0, 0, 1)], [('eat_04', 1.0, 1.0, 0, 1)]],
 'play':    [[('barking_01', 1.2, 1.2, 0, 1)], [('cute_07', 1.3, 1.35, 0, 1)]],
 'heart':   [[('cute_06', 1.1, 1.15, 0, 1)], [('cute_04', 1.1, 1.2, 0, 1)]],
 'hatch':   [[('bug_03', 1.0, 1.0, 120, 1), ('Peeps', 1.0, 1.0, 0, 1)],
             [('bug_01', 1.0, 1.0, 90, 1), ('bug_01', 1.1, 1.1, 120, 1), ('cute_08', 1.3, 1.4, 0, 1)]],
 'evolve':  [[('ooh', 1.0, 1.3, 40, .9), ('roar_02', 1.1, 1.25, 0, 1)]],
 'medal':   [[('cute_05', 1.1, 1.2, 70, 1), ('cute_05', 1.2, 1.35, 0, 1)], [('cute_08', 1.2, 1.4, 0, 1)]],
 'deny':    [[('grunt_03', 1.0, 1.0, 0, 1)], [('misc_04', 1.0, 1.0, 0, 1)], [('hurt_05', 1.0, 0.9, 0, 1)]],
 'bye':     [[('Whinny', 1.0, 0.85, 0, .9)], [('howl', 0.95, 0.75, 0, 1)]],
 'level':   [[('cute_02', 1.0, 1.3, 0, 1)], [('cute_05', 1.1, 1.3, 0, 1)]],
 'hit':     [[('hurt_04', 1.0, 1.0, 0, 1)], [('monster_03', 1.0, 1.0, 0, 1)], [('grunt_02', 1.2, 1.2, 0, 1)]],
 'beam':    [[('alien_06', 1.0, 1.0, 0, 1)], [('alien_05', 1.0, 1.0, 0, 1)], [('weird_02', 1.2, 1.5, 0, 1)]],
 'status':  [[('alien_03', 1.0, 1.0, 0, 1)], [('weird_01', 1.0, 1.0, 0, 1)], [('spit_02', 1.0, 1.0, 0, 1)]],
 'super':   [[('roar_01', 1.0, 1.0, 0, 1)], [('monster_06', 1.1, 1.1, 0, 1)], [('scream_02', 1.25, 1.25, 0, .9)]],
 'faint':   [[('hurt_05', 0.9, 0.6, 0, 1)], [('howl', 0.8, 0.55, 0, 1)], [('monster_06', 0.8, 0.6, 0, 1)]],
 'victory': [[('cute_05', 1.1, 1.2, 60, 1), ('cute_05', 1.2, 1.3, 60, 1), ('cute_05', 1.3, 1.5, 0, 1)],
             [('roar_02', 1.2, 1.4, 60, 1), ('cute_08', 1.3, 1.5, 0, 1)]],
 'back':    [[('weird_03', 1.0, 1.0, 0, .8)], [('misc_03', 0.9, 0.8, 0, .8)]],
 'swipe':   [[('breath', 1.6, 1.8, 0, .7)], [('spit_03', 1.3, 1.3, 0, .7)]],
 'bath':    [[('burble_01', 1.2, 1.2, 0, 1)], [('burble_02', 1.1, 1.1, 0, 1)], [('spit_01', 1.0, 1.0, 0, 1)]],
 'light':   [[('breath', 0.85, 0.75, 0, .8)], [('ooh', 0.8, 0.7, 0, .9)]],
 'miss':    [[('hurt_01', 1.0, 1.0, 0, 1)], [('cough_02', 1.0, 1.0, 0, 1)], [('Bark', 0.8, 0.8, 0, 1)]],
 'punch':   [[('grunt_04', 1.0, 1.0, 0, 1)], [('grunt_05', 1.1, 1.1, 0, 1)], [('hurt_02', 1.1, 1.1, 0, 1)],
             [('monster_05', 1.0, 1.0, 0, 1)]],
 'neutral': [[('cute_04', 1.0, 1.0, 0, 1)]],
 'eggtap':  [[('bug_01', 1.0, 1.0, 0, 1)], [('bug_04', 1.1, 1.1, 0, 1)], [('misc_07', 1.0, 1.0, 0, 1)]],
 'hungry':  [[('Meow', 0.95, 0.85, 0, 1)], [('cute_09', 0.95, 0.85, 90, 1), ('cute_09', 0.9, 0.78, 0, 1)], [('burble_02', 0.85, 0.85, 80, .8), ('cute_10', 1.0, 0.85, 0, 1)]],
 'bored':   [[('misc_09', 1.0, 0.9, 0, 1)], [('weird_05', 1.05, 0.9, 0, 1)], [('nose', 0.9, 0.9, 60, .7), ('burble_01', 1.0, 0.95, 0, .9)]],
 'yawn':    [[('breath', 0.85, 0.8, 30, .8), ('howl', 0.75, 0.6, 0, 1)], [('ooh', 0.85, 0.7, 60, 1), ('breath', 0.75, 0.7, 0, .7)]],
 'dirty':   [[('cough_01', 1.0, 1.0, 0, 1)], [('spit_03', 1.0, 1.0, 60, .8), ('grunt_05', 1.0, 0.9, 0, 1)], [('nose', 1.0, 1.0, 50, .8), ('cough_02', 1.05, 1.0, 0, 1)]],
 'alarm':   [[('cute_05', 1.2, 1.3, 60, 1), ('cute_05', 1.2, 1.3, 60, 1), ('cute_05', 1.25, 1.4, 0, 1)], [('Squeal', 1.1, 1.15, 0, 1)], [('scream_01', 1.15, 1.15, 0, .9)]],
 'evoready': [[('ooh', 1.0, 1.2, 40, .9), ('roar_02', 1.1, 1.25, 0, 1)], [('cute_02', 1.0, 1.3, 60, 1), ('roar_01', 1.2, 1.3, 0, 1)]],
 'egg':     [[('bug_01', 1.0, 1.0, 140, 1), ('bug_01', 1.1, 1.1, 0, 1)], [('bug_03', 1.0, 1.0, 0, 1)], [('misc_07', 1.0, 1.0, 120, .9), ('bug_01', 1.15, 1.15, 0, 1)]],
 'lullaby': [[('snore', 0.9, 0.9, 350, 1), ('snore', 0.85, 0.85, 0, .8)], [('breath', 0.7, 0.65, 250, .7), ('snore', 0.95, 0.9, 0, .9)]],
 'morning': [[('ooh', 1.1, 1.35, 60, 1), ('cute_02', 1.0, 1.15, 0, 1)], [('breath', 0.9, 0.9, 40, .7), ('cute_05', 1.0, 1.15, 0, 1)]],
}

def load(p):
    w = wave.open(p)
    if w.getframerate() != R or w.getnchannels() != 1 or w.getsampwidth() != 2:
        sys.exit(p + ': cần WAV 16 kHz mono 16-bit')
    d = w.readframes(w.getnframes())
    return list(struct.unpack('<%dh' % (len(d) // 2), d))

def trim(s, th=0.03):
    pk = max(1, max(abs(x) for x in s))
    on = [i for i, x in enumerate(s) if abs(x) > pk * th]
    return s[on[0]:on[-1] + 1] if on else s

def glide(s, k0, k1):
    """Phát lại với tốc độ đổi dần k0 -> k1 (đổi cao độ và độ dài cùng lúc)."""
    out, pos, n = [], 0.0, len(s)
    while pos < n - 1:
        k = k0 + (k1 - k0) * pos / n
        i = int(pos); f = pos - i
        out.append(s[i] * (1 - f) + s[i + 1] * f)
        pos += k
    return out

def fade(s, ms=4):
    m = min(len(s) // 2, R * ms // 1000)
    for i in range(m):
        s[i] *= i / m; s[-1 - i] *= i / m
    return s

def main(src, dst):
    os.makedirs(dst, exist_ok=True)
    cache, total = {}, 0
    for kind, variants in RECIPES.items():
        for vi, parts in enumerate(variants, 1):
            out = []
            for name, k0, k1, gap, gain in parts:
                if name not in cache:
                    cache[name] = trim(load(os.path.join(src, name + '.wav')))
                seg = fade(glide(cache[name], k0, k1))
                pk = max(1, max(abs(x) for x in seg))
                out += [x * gain * 26000 / pk for x in seg] + [0.0] * (R * gap // 1000)
            data = struct.pack('<%dh' % len(out), *[max(-32767, min(32767, int(x))) for x in out])
            with wave.open(os.path.join(dst, '%s_%d.wav' % (kind, vi)), 'wb') as w:
                w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes(data)
            total += len(out)
    print('make_sfx: %d đoạn, %.1f s' % (sum(len(v) for v in RECIPES.values()), total / R))

if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
