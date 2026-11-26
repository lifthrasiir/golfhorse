// Bit-field spec chars of the extended family: code = cm<<10 | flag<<8 | p3<<6 | p2<<4 | p1<<2 | p0
// cm field: 0 = letter c, 1 = no letter, 2 = class of c;  flag: 0 none, 1 q, 2 k, 3 pq (parent's previous child)
const CM = { 1: 0, 0: 1, 2: 2 }, FL = { '': 0, q: 1, k: 2, pq: 3 };
const code = sp => { const [cm, fl, ps] = sp.split('/'); let v = CM[cm] << 10 | FL[fl] << 8; for (let i = 0; i < 4; i++) v |= ps[i] << 2 * i; return v; };
const bytes = v => v < 128 ? 1 : v < 2048 ? 2 : 3;
const bad = v => [34, 92, 10, 13].includes(v) || v >= 0xd800 && v < 0xe000;
module.exports = { code, bytes, bad };
