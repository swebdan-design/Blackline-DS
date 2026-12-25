"""The skateboard, the skater and the parked cars, built in Blender and written out for the game.

    pip install bpy && python3 tools/models.py [preview.png]

Writes arm9/models.c and arm9/models.h. x across, y up, z along; the face or toe looks along +z.
"""
import math, os, sys
import bpy, bmesh
from mathutils import Vector
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
rgb = lambda r, g, b: r | g << 5 | b << 10
# name: (ink grey 0-31, colour when Loud, outline group). MAIN is whatever the game draws the part with
MAT = {'main': (0, 0, 0), 'grip': (0, rgb(7, 6, 11), 52), 'edge': (31, rgb(31, 22, 8), 57), 'under': (31, rgb(31, 7, 16), 57), 'stripe': (4, rgb(6, 28, 31), 57), 'truck': (18, rgb(24, 25, 28), 54), 'wheel': (31, rgb(31, 31, 22), 58),
       'upper': (31, rgb(31, 31, 31), 59), 'sole': (6, rgb(9, 8, 14), 53), 'flash': (2, rgb(31, 7, 16), 59), 'lace': (14, rgb(20, 21, 25), 59), 'inside': (5, rgb(20, 14, 4), 1), 'fold': (24, rgb(26, 23, 2), 1), 'hood': (6, rgb(24, 4, 14), 1), 'skin': (28, rgb(27, 17, 12), 1), 'shade': (20, rgb(22, 12, 9), 1),
       'hair': (0, rgb(7, 4, 5), 1), 'lens': (0, rgb(2, 2, 6), 1), 'band': (31, rgb(31, 31, 31), 1), 'glass': (5, rgb(12, 24, 28), 30), 'tyre': (0, rgb(4, 3, 7), 31), 'hub': (22, rgb(24, 25, 28), 31), 'lamp': (31, rgb(31, 31, 16), 45), 'tail': (26, rgb(31, 5, 6), 45), 'trim': (9, rgb(10, 9, 15), 29), 'plate': (30, rgb(31, 31, 26), 29)}
NAMES = list(MAT); models = {}

class Mesh:
    def __init__(s): s.bm = bmesh.new()
    def quad(s, a, b, c, d, m):
        pts = []
        for p in (a, b, c, d):
            if not any((Vector(p) - q).length < 1e-6 for q in pts): pts.append(Vector(p))
        if len(pts) < 3: return
        f = s.bm.faces.new([s.bm.verts.new(p) for p in pts]); f.material_index = NAMES.index(m); return f
    def loft(s, rings, m, ends=(None, None)):                             # m: one material, or a function of (ring, side)
        n = len(rings[0])
        for i in range(len(rings) - 1):
            for k in range(n):
                j = (k + 1) % n; q = m(i, k) if callable(m) else m
                if q: s.quad(rings[i][k], rings[i][j], rings[i + 1][j], rings[i + 1][k], q)
        for r, e in ((rings[0], ends[0]), (rings[-1], ends[1])):
            if e:
                for k in range(1, n - 1, 2): s.quad(r[0], r[k], r[k + 1], r[min(k + 2, n - 1)], e)
    def box(s, x, y, z, hx, hy, hz, m, skip=''):
        c = [[(x + i * hx, y + hy * j, z + k * hz) for i, k in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for j in (-1, 1)]
        for k, t in enumerate(('b', 'r', 'f', 'l')):
            if t not in skip: s.quad(c[0][k], c[0][(k + 1) % 4], c[1][(k + 1) % 4], c[1][k], m)
        if 'd' not in skip: s.quad(*c[0], m)
        if 'u' not in skip: s.quad(*c[1], m)
    def done(s, name, k=8, solid=True):
        # Blender sorts out which way is outside: shared corners are joined, then every shell is turned to face out
        bmesh.ops.remove_doubles(s.bm, verts=s.bm.verts, dist=1e-4)
        if solid: bmesh.ops.recalc_face_normals(s.bm, faces=s.bm.faces)
        me = bpy.data.meshes.new(name); s.bm.to_mesh(me); models[name] = (me, k); return me

def ring(y, rx, rf, rb=None, cx=0, cz=0, n=6, turn=0):
    rb = rf if rb is None else rb; o = []
    for i in range(n):
        a = 2 * math.pi * (i + turn) / n; q = math.cos(a); o.append((cx + math.sin(a) * rx, y, cz + q * (rf if q > 0 else rb)))
    return o

# ---- the board. A real deck is 80 x 20 cm: against someone 1.75 m tall that is what these are, a touch wider
W, L = .19, .7
def board():
    m = Mesh(); up = lambda z: 0 if abs(z) < .4 else .105 * ((abs(z) - .4) / .265) ** 1.25; T = .044; Y = .186
    st = [(-L, .07), (-.665, .13), (-.58, .175), (-.43, W), (0, W), (.43, W), (.58, .175), (.665, .13), (L, .07)]
    rows = [((-w, Y + up(z), z), (w, Y + up(z), z), (w, Y + up(z) - T, z), (-w, Y + up(z) - T, z)) for z, w in st]
    for i in range(len(rows) - 1):
        a, b = rows[i], rows[i + 1]; under = 'stripe' if i in (2, 5) else 'under'
        m.quad(a[0], a[1], b[1], b[0], 'grip'); m.quad(a[1], a[2], b[2], b[1], 'edge'); m.quad(a[3], a[0], b[0], b[3], 'edge'); m.quad(a[2], a[3], b[3], b[2], under)
    m.quad(*rows[0], 'edge'); m.quad(*rows[-1], 'edge')
    for e in (-1, 1):
        z = e * .39; m.box(0, .128, z, .045, .02, .062, 'truck', 'ud'); m.box(0, .078, z, .098, .02, .024, 'truck')
        for s in (-1, 1):
            c = [(s * .1, .056 + .056 * math.sin(a), z + .056 * math.cos(a)) for a in (i * math.pi / 3 for i in range(6))]; o = [(s * .162, y, q) for _, y, q in c]
            m.loft([c, o], 'wheel', (None, 'wheel'))
    m.done('board')

def shoe():
    m = Mesh(); B = -.105
    plan = [(-.155, .05), (-.11, .076), (.06, .078), (.17, .088), (.255, .068), (.285, .035)]
    pts = [(w, z) for z, w in plan] + [(-w, z) for z, w in reversed(plan)]
    m.loft([[(x, B, z) for x, z in pts], [(x, B + .036, z) for x, z in pts]], 'sole', ('sole', None))
    h = [.13, .17, .15, .082, .05, .02]; rows = []
    for (z, w), y in zip(plan, h): rows.append([(-w * .97, B + .036, z), (-w * .7, B + .036 + y, z), (w * .7, B + .036 + y, z), (w * .97, B + .036, z)])
    for i in range(5):
        a, b = rows[i], rows[i + 1]; side = 'flash' if i == 2 else 'upper'
        m.quad(a[0], a[1], b[1], b[0], side); m.quad(a[1], a[2], b[2], b[1], 'lace' if i == 2 else 'upper'); m.quad(a[2], a[3], b[3], b[2], side)
    m.quad(*rows[0], 'upper'); m.quad(*rows[-1], 'upper'); m.done('shoe')

# ---- the body. Sizes across are tenths of its height divided by ten; y runs 0 to 1 from one joint to the next
def body():
    m = Mesh(); m.loft([ring(0, .7, .72), ring(.5, .67, .69), ring(1, .58, .6)], 'main', ('main', 'main')); m.done('thigh')
    m = Mesh(); m.loft([ring(0, .56, .6), ring(.45, .6, .56, .68), ring(.8, .63, .66), ring(.88, .6, .62), ring(1, .7, .78, .68)], lambda i, k: 'fold' if i == 2 else 'main', ('main', 'inside')); m.done('shin')
    m = Mesh(); m.loft([ring(0, .82, .62, .7, n=8), ring(1, .94, .72, n=8)], 'main', ('main', None)); m.done('hips')
    # torso: a loose hooded top. z here points out of his back
    m = Mesh(); rs = [ring(0, .9, .72, n=8), ring(.1, 1.04, .82, n=8), ring(.5, 1.0, .74, n=8), ring(.84, 1.12, .66, n=8), ring(.97, .8, .52, n=8), ring(1.03, .4, .36, n=8)]
    m.loft(rs, lambda i, k: 'hood' if i == 0 else 'main', ('inside', 'main'))
    m.quad((-.55, .14, -.86), (.55, .14, -.86), (.4, .42, -.82), (-.4, .42, -.82), 'hood')
    h = [ring(.74, .5, .3, .1, cz=.62, n=6), ring(.86, .72, .42, .3, cz=.62, n=6), ring(1.04, .66, .3, .4, cz=.52, n=6)]; m.loft(h, 'hood', ('hood', 'inside')); m.done('torso')
    m = Mesh(); m.loft([ring(-.08, .4, .4), ring(.12, .52, .52), ring(1.04, .42, .42)], 'main', ('main', 'main')); m.done('arm')
    m = Mesh(); m.loft([ring(0, .42, .42), ring(.6, .44, .46), ring(.86, .4, .42), ring(1, .33, .34)], lambda i, k: 'hood' if i == 2 else 'main', (None, 'inside')); m.done('fore')
    m = Mesh(); m.loft([[(-.2, 0, -.26), (.2, 0, -.26), (.2, 0, .26), (-.2, 0, .26)], [(-.24, .55, -.34), (.2, .55, -.34), (.2, .55, .34), (-.24, .55, .34)], [(-.3, 1.15, -.24), (.02, 1.15, -.24), (.02, 1.15, .24), (-.3, 1.15, .24)]], 'main', (None, 'main'))
    m.loft([[(.1, .12, .2), (.2, .12, .3), (.1, .4, .36)], [(.0, .7, .5), (.1, .7, .56), (0, .86, .5)]], 'main', (None, 'main')); m.done('hand')
    # head, sizes in tenths of a head-and-a-bit; y from the middle of the skull
    m = Mesh(); N = 8; sk = [ring(-.62, .22, .3, .1, cz=.2, n=N), ring(-.42, .36, .4, .3, cz=.08, n=N), ring(-.05, .44, .5, .48, n=N), ring(.36, .46, .5, .52, n=N)]
    m.loft(sk, lambda i, k: 'skin', ('shade', None))
    m.quad((-.07, -.02, .5), (.07, -.02, .5), (.09, -.2, .66), (-.09, -.2, .66), 'skin'); m.quad((-.09, -.2, .66), (.09, -.2, .66), (.07, -.24, .46), (-.07, -.24, .46), 'shade')
    for s in (-1, 1): m.box(s * .46, -.06, -.02, .05, .11, .07, 'skin', 'l' if s > 0 else 'r')
    m.loft([ring(-.02, .47, .54, n=N, cz=.01), ring(.2, .49, .55, n=N, cz=.01)], lambda i, k: 'lens' if k in (0, 1, 6, 7) else None)
    hair = [ring(-.4, .4, .3, .42, cz=-.02, n=N), ring(-.15, .5, .4, .58, cz=-.02, n=N), ring(.36, .52, .5, .6, n=N)]; m.loft(hair, lambda i, k: 'hair' if k in (2, 3, 4, 5) else None)
    # the cap: a round crown, a strap at the back, a flat peak
    m.loft([ring(.3, .55, .6, .62, n=N), ring(.42, .55, .6, .62, n=N), ring(.72, .46, .5, .52, n=N), ring(.9, .22, .24, n=N)], lambda i, k: 'band' if i == 0 and k in (3, 4) else 'main', (None, 'main'))
    pk = [[(-.42, .33, .36), (.42, .33, .36), (.42, .4, .36), (-.42, .4, .36)], [(-.4, .3, .82), (.4, .3, .82), (.4, .36, .82), (-.4, .36, .82)], [(-.2, .27, 1.02), (.2, .27, 1.02), (.2, .33, 1.02), (-.2, .33, 1.02)]]; m.loft(pk, 'main', (None, 'main')); m.done('head')

def car():
    m = Mesh(); st = [(-3.95, 1.35, .62, 1.3), (-3.6, 1.62, .5, 1.52), (-1.9, 1.7, .5, 1.6), (1.6, 1.7, .5, 1.6), (3.3, 1.64, .5, 1.42), (3.95, 1.3, .62, 1.12)]
    rows = []
    for z, w, lo, hi in st: mid = lo + (hi - lo) * .55; rows.append([(-w * .96, lo, z), (-w, mid, z), (-w * .92, hi, z), (w * .92, hi, z), (w, mid, z), (w * .96, lo, z)])
    m.loft(rows, lambda i, k: None if k == 5 else 'trim' if k in (0, 4) else 'main', ('main', 'main'))
    # cabin: dark glass between pale pillars
    b = [(-1.5, 1.58, -2.5), (1.5, 1.58, -2.5), (1.5, 1.58, 1.75), (-1.5, 1.58, 1.75)]; t = [(-1.2, 2.7, -1.75), (1.2, 2.7, -1.75), (1.2, 2.7, .75), (-1.2, 2.7, .75)]
    m.loft([b, t], 'glass', (None, 'main'))
    for s in (-1, 1): lerp = lambda q, z0, z1: (s * (1.5 - .3 * q + .015), 1.58 + 1.12 * q, z0 + (z1 - z0) * q); m.quad(lerp(0, -.42, -.42), lerp(0, -.22, -.22), lerp(1, -.42, -.42), lerp(1, -.42, -.42), 'main'); m.quad(lerp(0, -.42, -.3), lerp(0, -.2, -.2), lerp(1, -.2, -.2), lerp(1, -.42, -.42), 'main')
    for s in (-1, 1):
        for z in (-2.35, 2.45):
            c = [(s * 1.74, .52 + .52 * math.sin(a), z + .52 * math.cos(a)) for a in ((i + .5) * math.pi / 4 for i in range(8))]; n = [(s * 1.45, y, q) for _, y, q in c]; m.loft([n, c], 'tyre', (None, 'tyre')); h = [(s * 1.755, .52 + .27 * math.sin(a), z + .27 * math.cos(a)) for a in (i * math.pi / 2 for i in range(4))]; m.quad(*h, 'hub')
        m.quad((s * .72, .95, 3.965), (s * 1.2, .95, 3.93), (s * 1.2, 1.1, 3.9), (s * .72, 1.1, 3.965), 'lamp'); m.quad((s * .8, 1.0, -3.965), (s * 1.28, 1.0, -3.93), (s * 1.28, 1.2, -3.93), (s * .8, 1.2, -3.965), 'tail')
    for z in (-1, 1): m.quad((-.4, .72, z * 3.97), (.4, .72, z * 3.97), (.4, .9, z * 3.97), (-.4, .9, z * 3.97), 'plate')
    m.done('car')

def out():
    h = open(ROOT + '/arm9/models.h', 'w'); c = open(ROOT + '/arm9/models.c', 'w'); n_all = 0
    h.write('// Written by tools/models.py from Blender. Do not edit.\n#pragma once\n#include <stdint.h>\ntypedef struct { int16_t v[4][3]; int8_t n[3]; uint8_t ink, id; uint16_t loud; } MQuad;       // 128 steps to a unit. id 0: takes the colour it is drawn with\n')
    c.write('// Written by tools/models.py from Blender. Do not edit.\n#include "models.h"\n')
    for name, (me, k) in models.items():
        qs = []
        cen = {'car': Vector((0, 1.2, 0))}.get(name)
        for f in me.polygons:
            v = [me.vertices[i].co for i in f.vertices]; n = f.normal.copy(); mt = NAMES[f.material_index]
            if mt in ('hub', 'lamp', 'tail', 'plate', 'glass') and cen and n.dot(f.center - cen) < 0: n = -n
            if name == 'torso' and mt == 'hood' and f.center.z < -.7 and n.z > 0: n = -n
            if name == 'head' and mt in ('lens', 'hair') and n.dot(Vector((f.center.x, 0, f.center.z))) < 0: n = -n
            for a in range(0, 1 if len(v) < 5 else len(v) - 2, 2): qs.append(([v[0], v[a + 1], v[a + 2], v[min(a + 3, len(v) - 1)]], n, mt))
        qs.sort(key=lambda q: (MAT[q[2]][2] != 0, MAT[q[2]][2], q[2])); n_all += len(qs)
        h.write('#define N_%s %d\nextern const MQuad m_%s[N_%s];\n' % (name.upper(), len(qs), name, name.upper()))
        c.write('const MQuad m_%s[N_%s] = {\n' % (name, name.upper()))
        for v, n, mt in qs: ink, loud, i = MAT[mt]; c.write('{{%s}, {%d, %d, %d}, %d, %d, 0x%04X},\n' % (', '.join('{%d, %d, %d}' % tuple(round(x * 128) for x in p) for p in v), *(round(x * 100) for x in n), ink, i, loud))
        c.write('};\n'); print('%-6s %3d shapes' % (name, len(qs)))
    print('all    %3d' % n_all)

def preview(path):
    sc = bpy.context.scene
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    base = {'thigh': (28, 26, 4), 'shin': (28, 26, 4), 'hips': (28, 26, 4), 'torso': (29, 8, 17), 'arm': (29, 8, 17), 'fore': (29, 8, 17), 'hand': (27, 17, 12), 'head': (6, 10, 28), 'car': (28, 9, 16)}
    def mats(name):
        o = []
        for k in NAMES:
            c = MAT[k][1]; r = base.get(name, (20, 20, 20)) if k == 'main' else (c & 31, c >> 5 & 31, c >> 10); q = bpy.data.materials.new(name + k); b = q.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value = [(x / 31) ** 2.2 for x in r] + [1]; b.inputs['Roughness'].default_value = .6; o.append(q)
        return o
    at = [('board', -1.7, 1.55, 1.5, 0, 0), ('board', .1, 1.75, 1.5, 0, 1), ('shoe', 1.35, 1.6, 2.4, 0, 0), ('head', -2.0, 0, .75, 0, 0), ('head', -.9, 0, .75, 1, 0), ('torso', .1, -.45, .55, 0, 0), ('torso', 1.3, -.45, .55, 1, 0), ('shin', 2.2, -.4, .5, 0, 0), ('hand', 2.9, 0, .6, 0, 0), ('car', 0, -2.6, .42, 0, 0)]
    for name, x, y, s, back, flip in at:
        me = models[name][0]; ob = bpy.data.objects.new(name, me.copy()); [ob.data.materials.append(q) for q in mats(name)]; sc.collection.objects.link(ob); ob.scale = (s, s, s); ob.location = (x, 0, y); ob.rotation_euler = (math.pi / 2 + (2.2 if flip else 0), 0, math.radians(35 + (180 if back else 0) + (180 if name in ('torso',) else 0) + (25 if name in ('board', 'car') else 0)))
    cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); cam.data.type = 'ORTHO'; cam.data.ortho_scale = 6.6; cam.location = (.4, -12, 4); cam.rotation_euler = (math.radians(72), 0, 0); sc.collection.objects.link(cam); sc.camera = cam
    su = bpy.data.objects.new('s', bpy.data.lights.new('s', 'SUN')); su.data.energy = 3.2; su.rotation_euler = (.7, .3, .5); sc.collection.objects.link(su)
    w = bpy.data.worlds.new('w'); sc.world = w; w.node_tree.nodes['Background'].inputs[0].default_value = (.35, .35, .45, 1)
    sc.render.engine = 'CYCLES'; sc.cycles.samples = 16; sc.cycles.device = 'CPU'; sc.render.resolution_x = 1100; sc.render.resolution_y = 950; sc.view_settings.view_transform = 'Standard'; sc.render.filepath = os.path.abspath(path); bpy.ops.render.render(write_still=True)

board(); shoe(); body(); car(); out()
if len(sys.argv) > 1: preview(sys.argv[1])
