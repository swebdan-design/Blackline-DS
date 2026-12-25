// Takes the pictures Blackline shares with its sister game, Nightjar, straight from that game's own art, so the two always match.
//   node tools/nightjar.js /path/to/nightjar        writes data/nj.bin and arm9/nj.h
// It only reads from there. Everything is four colours a dot: 0 clear, 1 ink, 2 paper, 3 grey
const fs = require('fs'), path = require('path'), N = process.argv[2]; if (!N) throw 'where is Nightjar?';
const src = f => fs.readFileSync(path.join(N, 'concept', f), 'utf8'), out = path.join(__dirname, '..');
const { DS, UI } = eval('(()=>{' + src('engine.js').replace('return { NIGHTS,', 'return { TEX, GLASS, NIGHTS,') + src('ui.js') + ';return {DS,UI}})()'), { mod } = DS;
const pack = (w, h, bpp, f) => { const b = Buffer.alloc(w * h / 4); for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const i = y * w + x; b[i >> 2] |= (f(x, y) & 3) << (i & 3) * 2; } return b; };
global.bakeEnv = { DS, pack }; const street = require(path.resolve(N, 'ds/tools/street_art.js')), S = Object.fromEntries(street.parts);
const signs = pack(128, 64, 2, (X, Y) => { const w = DS.SIGNS[X >> 4]; if (!w) return 0; const u = ((X & 15) + .5) / 16, v = (Y + .5) / 64, k = (v - .04) / .92 * w.length; return u < .09 || u > .91 || v < .025 || v > .975 || w[Math.floor(k)]?.[Math.floor(mod(k, 1) * 9 - 1)]?.[Math.floor(u * 7 - 1)] ? 2 : 1; });
const shop = pack(64, 64, 2, (x, y) => { const u = x / 64 * 9, v = 8 - (y + .5) / 8, lit = v < 4.6 && v > .7 && u > .9 && mod(u, 2.7) > .35; return lit ? v < 2.2 && mod(u * 3 | 0, 3) === 1 ? 0 : 1 : v > 5 && v < 6.6 ? 2 : 3; });
const parts = { FOLK: S.S_FOLK, CAR: S.S_CAR, SIGN: [signs], SHOP: [shop], WALL: [pack(32, 32, 2, (x, y) => Math.min(3, DS.TEX[y * 32 + x]))], GLASS: [pack(32, 32, 2, (x, y) => Math.min(3, DS.GLASS[y * 32 + x]))], BROLLY: S.S_BROLLY, CART: S.S_CART };
let n = 0; const h = ['// Made by tools/nightjar.js from the art of Nightjar: do not edit', '#pragma once', '#include <stdint.h>']; for (const k in parts) { h.push(`#define NJ_${k} ${n}`); n += Buffer.concat(parts[k]).length; }
h.push('// roofline from tail to nose, in 32nds', 'typedef struct { int16_t L, W, H, p[6][2]; } CarShape;', `static const CarShape car_shape[] = {${street.CARS.map(c => `{${[c.L, c.W, c.H].map(v => Math.round(v * 32))}, {${c.p.map(q => `{${q.map(v => Math.round(v * 32))}}`)}}}`)}};`);
const all = Buffer.concat(Object.values(parts).flat()); fs.writeFileSync(path.join(out, 'data/nj.bin'), all); fs.writeFileSync(path.join(out, 'arm9/nj.h'), h.join('\n') + '\n'); console.log(all.length, DS.SIGNS.length, 'signs');
