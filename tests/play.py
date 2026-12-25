"""Random play in the emulator: python3 tests/play.py SEED SECONDS. Needs a build made with DEFINES=-DPROBE."""
import random, sys, time; sys.path.insert(0, __file__.rsplit('/', 1)[0])
from emu import *
seed, secs = int(sys.argv[1]), float(sys.argv[2]); r = random.Random(seed); e = Emu('blackline.nds'); e.run(200); e.run(4, 'A'); e.run(10)
if seed: e.set(3, seed % 5); e.set(2, seed % 9, 1)
end = time.time() + secs; n = 0; last = e.dbg(5); modes = set(); worst = 0; bad = 0; base = e.dbg(6); f0 = e.dbg(5); st0 = e.dbg(18)
while time.time() < end:
    k = r.choice(['A', 'A', 'A L', 'A R', 'B', 'B UP', 'B LEFT', 'B RIGHT', 'B Y', 'B X', 'X', 'Y', 'Y', 'A Y', 'L R', 'L', 'R', 'UP', 'DOWN', '', 'START', 'A START', 'SELECT', 'R UP', 'DOWN A']); f = r.randrange(3, 40); e.run(f, k); n += f
    if r.random() < .01: e.put(r.randrange(-180, 180), 3, r.randrange(75, 600), r.random() * 6, 8, r.choice([0, 1, 4]))
    d = e.dbg(0, 32); modes.add(d[7]); bad += f > 14 and d[5] == last; last = d[5]
print('seed %d: %d s played, %d pictures, %d late, modes %s, page %d, most corners %d, most shapes %d, frozen %d, stalls %d, slowest lower screen %dk scene %dk' % (seed, n // 60, last - f0, e.dbg(6) - base, sorted(modes), e.dbg(12), e.dbg(21), e.dbg(22), bad, e.dbg(18) - st0, e.dbg(29) // 1000, e.dbg(30) // 1000)); e.shot('/tmp/play%d.png' % seed); sys.exit(bad > 0 or e.dbg(18) - st0 > 3)
