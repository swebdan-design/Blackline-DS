"""Saves, switches off, starts again and looks: python3 tests/save.py card.img. The build needs DEFINES=-DPROBE."""
import subprocess, sys; sys.path.insert(0, __file__.rsplit('/', 1)[0])
from emu import *
def start(img):
    so = os.environ.get('MELONDS_CORE', '/home/user/libretro/melonds/melonds_libretro.so'); c = C.CDLL(so)                # the core has no option for a card, so set it by hand
    at = {l.split()[2]: int(l.split()[0], 16) for l in subprocess.run(['nm', so], capture_output=True, text=True).stdout.splitlines() if len(l.split()) == 3}; base = C.cast(c.retro_init, C.c_void_p).value - at['retro_init']
    C.c_int.from_address(base + at['_ZN6Config10DLDIEnableE']).value = 1; (C.c_char * 1024).from_address(base + at['_ZN6Config10DLDISDPathE']).value = ('../' * 9 + os.path.abspath(img)[1:]).encode()
    e = Emu('blackline.nds'); e.run(260); return e
if len(sys.argv) > 2:
    e = start(sys.argv[1]); rd = e.sym['ride'] - 0x2000000; ch = e.sym['cheat'] - 0x2000000; get = lambda: (C.string_at(e.ram + rd, 4)[0], list(C.string_at(e.ram + ch, 9)))
    if sys.argv[2] == 'a': e.run(4, 'A'); e.run(20); e.set(3, 3); e.set(2, 1, 1); e.set(2, 7, 1); [(e.run(4, k), e.run(4)) for k in ('START', 'DOWN', 'DOWN', 'DOWN', 'DOWN', 'A', 'UP', 'A')]; e.run(20); e.shot('/tmp/save.png')
    print('SEEN', get())
else:
    out = [subprocess.run([sys.executable, __file__, sys.argv[1], k], capture_output=True, text=True).stdout for k in 'ab']; seen = [[l for l in o.splitlines() if 'SEEN' in l] for o in out]; print(seen); sys.exit(seen[0] != seen[1] or not seen[0])
