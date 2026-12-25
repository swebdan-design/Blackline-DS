#!/usr/bin/env python3
"""Makes every sound in the game from scratch: python3 tools/sound.py
Writes data/snd.bin and arm9/snd.h. Loops are whole cycles, so they join without a click."""
import math, os, random, struct
SR = 16384; W = 2 * math.pi; rnd = random.Random(7); out = []
hz = lambda n: 440 * 2 ** ((n - 69) / 12)
def add(name, b, note, loop, level):
    peak = max(abs(v) for v in b) or 1; b = b[: len(b) & ~1]; out.append((name, [int(v / peak * level * 32000) for v in b], note, loop))
def tone(note, n, harm, detune=(1,)):                       # a loop of n samples, every partial bent to fit it exactly
    b = [0.0] * n
    for d in detune:
        for h, a in harm:
            c = round(hz(note) * h * d * n / SR); p = rnd.random() * W
            if a < .004 or c * SR / n > SR * .45: continue
            for i in range(n): b[i] += a * math.sin(W * c * i / n + p)
    return b
def hit(sec, fn): n = int(sec * SR); return [fn(i / SR, rnd.random() * 2 - 1) * min(1, (n - i) / 400) for i in range(n)]
saw = lambda fc, top: [(h, 1 / h / math.sqrt(1 + (h * fc[0] / fc[1]) ** 4)) for h in range(1, top)]
# the band
for n in (45, 53, 61, 69): add('BRASS', tone(n, 16384, saw((hz(n), 620 + hz(n)), 14), (1, 1.004, .9965)), n, 1, .8)
for n in (57, 69): add('LEAD', tone(n, 8192, saw((hz(n), 1500), 16), (1, 1.003)), n, 1, .7)
def pluck(f, bright, dk): return lambda t, x: sum(math.sin(W * f * h * t) / h * math.exp(-t * dk * (1 + h * .5)) for h in range(1, bright)) * min(1, t * 500)
add('BASS', hit(.9, pluck(hz(36), 5, 2.6)), 36, 0, .95)
add('SLAP', hit(.4, lambda t, x: pluck(hz(36), 14, 4.5)(t, x) + x * math.exp(-t * 160) * .5), 36, 0, .95)
add('KEYS', hit(1.5, lambda t, x: (math.sin(W * hz(69) * t + 1.3 * math.exp(-t * 9) * math.sin(W * hz(69) * 3 * t)) + .3 * math.sin(W * hz(69) * 1.003 * t)) * math.exp(-t * 3.2) * min(1, t * 700)), 69, 0, .7)
add('CLAV', hit(.28, lambda t, x: sum((1 if h & 1 else .4) / h * math.sin(W * hz(60) * h * t) for h in range(1, 18)) * math.exp(-t * 14) * min(1, t * 900)), 60, 0, .7)
ph = [0.0]
def kick(t, x): ph[0] += (46 + 130 * math.exp(-t / .03)) / SR; return math.sin(W * ph[0]) * math.exp(-t / .16) + x * .15 * math.exp(-t * 200)
add('KICK', hit(.45, kick), 60, 0, 1)
lp = [0.0, 0.0]
def high(x, k, i): lp[i] += (x - lp[i]) * k; return x - lp[i]
add('SNARE', hit(.35, lambda t, x: high(x, .3, 0) * math.exp(-t / .07) + .5 * math.sin(W * 185 * t) * math.exp(-t / .05)), 60, 0, .8)
add('BRUSH', hit(.22, lambda t, x: high(x, .5, 0) * math.exp(-t / .06) * min(1, t * 40)), 60, 0, .55)
add('HAT', hit(.09, lambda t, x: high(x, .75, 1) * math.exp(-t / .018)), 60, 0, .5)
add('RIDE', hit(.9, lambda t, x: (sum(math.sin(W * 520 * r * t + r) for r in (1, 1.48, 1.8, 2.55, 2.63, 3.9)) / 6 + high(x, .7, 1) * .3) * math.exp(-t / .25)), 60, 0, .45)
# the street
def noise(n, lo, hi, lumps):                                # looping noise between two pitches, with a wheel's rumble in it
    b = [0.0] * n
    for _ in range(170):
        f = lo * (hi / lo) ** rnd.random(); c = round(f * n / SR); p = rnd.random() * W; a = (lo / f) ** .35
        for i in range(n): b[i] += a * math.sin(W * c * i / n + p)
    return [v * (1 - lumps + lumps * (.5 + .5 * math.cos(W * 6 * i / n)) ** 3) for i, v in enumerate(b)]
add('ROLL', noise(8192, 90, 2200, .35), 60, 1, .8)
add('GRIND', noise(8192, 700, 6000, .15), 60, 1, .7)
add('POP', hit(.12, lambda t, x: (math.sin(W * (900 - 2500 * t) * t) + x * .9) * math.exp(-t / .012) + .7 * math.sin(W * 240 * t) * math.exp(-t / .03)), 60, 0, 1)
add('LAND', hit(.2, lambda t, x: (x * .5 + math.sin(W * 120 * t)) * math.exp(-t / .035) + (x * .6 * math.exp(-(t - .03) / .012) if t > .03 else 0)), 60, 0, 1)
add('CLICK', hit(.05, lambda t, x: (math.sin(W * 1900 * t) + x * .4) * math.exp(-t / .007)), 60, 0, .7)
add('SLAM', hit(.7, lambda t, x: (x * .5 + math.sin(W * 70 * t)) * math.exp(-t / .09) + sum(x * .5 * math.exp(-(t - q) / .02) for q in (.16, .27, .41) if t > q)), 60, 0, 1)
add('STEP', hit(.08, lambda t, x: (x * .4 + math.sin(W * 170 * t)) * math.exp(-t / .013)), 60, 0, .6)
add('WEB', hit(.3, lambda t, x: high(x, .25 + t, 0) * math.exp(-t / .07) * min(1, t * 60)), 60, 0, .8)
add('SPLASH', hit(.9, lambda t, x: high(x, .2, 0) * math.exp(-t / .2) * min(1, t * 90) * (.6 + .4 * math.sin(W * 17 * t))), 60, 0, .9)
add('SPRAY', hit(.35, lambda t, x: high(x, .8, 1) * min(1, t * 30) * min(1, (.35 - t) * 12)), 60, 0, .6)
here = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); off = 0; rows = []; blob = b''
for name, d, note, loop in out: rows.append('{%d,%d,%d,%d}' % (off, len(d) // 2, note, loop)); blob += struct.pack('<%dh' % len(d), *d); off += len(d) * 2
open(os.path.join(here, 'data/snd.bin'), 'wb').write(blob)
names = list(dict.fromkeys(o[0] for o in out)); h = '// made by tools/sound.py: do not edit\n#pragma once\n#include <stdint.h>\n// where it starts, how many words, the note it was made at, and if it loops\ntypedef struct { uint32_t off, len; uint8_t note, loop; } Snd;\n#define SND_RATE %d\nstatic const Snd snd[] = {%s};\nenum { ' % (SR, ','.join(rows))
h += ', '.join('S_%s = %d' % (n, [o[0] for o in out].index(n)) for n in names) + ' };\n'; open(os.path.join(here, 'arm9/snd.h'), 'w').write(h); print(len(out), 'sounds,', off // 1024, 'KB')
