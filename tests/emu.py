"""Runs the game in melonDS (libretro build) from Python. Set MELONDS_CORE to the core's .so file.
    e = Emu('blackline.nds'); e.run(60, 'A'); e.shot('a.png'); e.dbg(7)"""
import ctypes as C, os, struct, subprocess, sys, tempfile
from PIL import Image
KEY = dict(B=0, Y=1, SELECT=2, START=3, UP=4, DOWN=5, LEFT=6, RIGHT=7, A=8, X=9, L=10, R=11)
class Info(C.Structure): _fields_ = [('path', C.c_char_p), ('data', C.c_void_p), ('size', C.c_size_t), ('meta', C.c_char_p)]
class Var(C.Structure): _fields_ = [('key', C.c_char_p), ('value', C.c_char_p)]
class Emu:
    def __init__(s, rom, opts={}, save=None):
        s.dir = save or tempfile.mkdtemp(); s.opts = {b'melonds_boot_directly': b'enabled', b'melonds_threaded_renderer': b'disabled', b'melonds_jit_enable': b'disabled', b'melonds_screen_layout': b'Top/Bottom', **opts}; s.keys = set(); s.pic = None; s.snd = bytearray(); s.keep = []; s.log = []
        c = s.c = C.CDLL(os.environ.get('MELONDS_CORE', '/home/user/libretro/melonds/melonds_libretro.so')); d = s.dir.encode(); s.dbuf = C.create_string_buffer(d)
        LOG = C.CFUNCTYPE(None, C.c_int, C.c_char_p)
        def env(cmd, p):
            if cmd in (9, 31): C.cast(p, C.POINTER(C.c_char_p))[0] = C.cast(s.dbuf, C.c_char_p); return True
            if cmd == 10: s.fmt = C.cast(p, C.POINTER(C.c_int))[0]; return True
            if cmd == 15:
                v = C.cast(p, C.POINTER(Var))[0]
                if v.key in s.opts: v2 = C.cast(p, C.POINTER(Var)); v2[0].value = s.opts[v.key]; return True
                return False
            if cmd == 17: C.cast(p, C.POINTER(C.c_bool))[0] = False; return True
            return False
        def video(p, w, h, pitch):
            if p: s.pic = (C.string_at(p, pitch * h), w, h, pitch)
        def many(p, n): s.snd += C.string_at(p, n * 4); return n
        def state(port, dev, i, k): return int(dev == 1 and any(KEY[q] == k for q in s.keys))
        T = [('environment', C.CFUNCTYPE(C.c_bool, C.c_uint, C.c_void_p), env), ('video_refresh', C.CFUNCTYPE(None, C.c_void_p, C.c_uint, C.c_uint, C.c_size_t), video), ('audio_sample', C.CFUNCTYPE(None, C.c_int16, C.c_int16), lambda a, b: None), ('audio_sample_batch', C.CFUNCTYPE(C.c_size_t, C.c_void_p, C.c_size_t), many), ('input_poll', C.CFUNCTYPE(None), lambda: None), ('input_state', C.CFUNCTYPE(C.c_int16, C.c_uint, C.c_uint, C.c_uint, C.c_uint), state)]
        for n, t, f in T: q = t(f); s.keep.append(q); getattr(c, 'retro_set_' + n)(q)
        c.retro_init(); data = open(rom, 'rb').read(); s.rom = C.create_string_buffer(data, len(data)); s.info = Info(os.path.abspath(rom).encode(), C.cast(s.rom, C.c_void_p), len(data), None)
        if not c.retro_load_game(C.byref(s.info)): raise SystemExit('the core refused the game')
        c.retro_get_memory_data.restype = C.c_void_p; c.retro_get_memory_size.restype = C.c_size_t; s.ram = c.retro_get_memory_data(2)
        elf = 'build/arm9.elf'; s.at = None; nm = os.environ.get('WONDERFUL_TOOLCHAIN', '/opt/wonderful') + '/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-nm'
        if os.path.exists(elf): s.sym = {l.split()[2]: int(l.split()[0], 16) for l in subprocess.run([nm, elf], capture_output=True, text=True).stdout.splitlines() if len(l.split()) == 3}; s.at = s.sym.get('dbg', 0) - 0x2000000
    def run(s, n=1, keys=''):
        s.keys = set(keys.split())
        for _ in range(n): s.c.retro_run()
    def dbg(s, i, n=1): v = struct.unpack('<%di' % n, C.string_at(s.ram + s.at + i * 4, n * 4)); return v[0] if n == 1 else v
    def poke(s, i, v): C.memmove(s.ram + s.at + i * 4, struct.pack('<i', v), 4)
    def put(s, x, y, z, yaw=0, spd=0, mode=0):
        for i, v in enumerate((x * 16, y * 16, z * 16, yaw * 1000, spd * 16, mode)): s.poke(33 + i, int(v))
        s.poke(32, 1)
    def set(s, what, a, b=0): s.poke(33, a); s.poke(34, b); s.poke(32, what); s.run(6, ' '.join(s.keys))
    def shot(s, path=None, k=1):
        b, w, h, p = s.pic; m = Image.frombuffer('RGB', (w, h), b, 'raw', 'BGRX' if s.fmt == 1 else 'BGR;16', p, 1)
        if k > 1: m = m.resize((w * k, h * k), Image.NEAREST)
        if path: m.save(path)
        return m
def sheet(ims, cols, path): w, h = ims[0].size; o = Image.new('RGB', (cols * (w + 6), -(-len(ims) // cols) * (h + 6)), (90, 90, 120)); [o.paste(m, (i % cols * (w + 6), i // cols * (h + 6))) for i, m in enumerate(ims)]; o.save(path)
