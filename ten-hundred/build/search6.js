// node build/search6.js tmpl.js out.js [seconds] [seed]
// Level-perturbation lottery on top of build6: each perturbed level table and threshold is a new encoding;
// keeps the smallest verified program.
'use strict';
const fs = require('fs');
const b6 = require('./build6.js');
const [, , tf, outf, secs = '60', seed0 = '1'] = process.argv;
let seed = +seed0; const rnd = () => (seed = (seed * 1103515245 + 12345) >>> 0) / 2 ** 32;
const tmpl = fs.readFileSync(tf, 'utf8');
const r = b6.build(tmpl);
const { P, D, fixed } = r; const q0 = r.q;
const T = b6.tailInfo(P);
const L = P.levels;
const base = r.est;
console.error('start', r.bytes, 'est', base.toFixed(2));
let best = r; let bestSel = null;
// single-key deltas
const kd = [];
for (let k = 0; k < q0.length; k++) if (!fixed.has(k)) for (let ni = 0; ni < L.length; ni++) if (ni != q0[k]) {
  const qq = q0.slice(); qq[k] = ni; kd.push([b6.cost(D, P.bits, qq.map(i => L[i])) - base, k, ni]); }
kd.sort((a, b) => a[0] - b[0]);
const cheap = kd.filter(x => x[0] < 1.5);
console.error('cheap single moves', cheap.length);
const t0 = Date.now(); let tries = 0;
const ths = (process.env.THS || '1e5,2e5,3e5,4e5,5e5,6e5,7e5,8e5,9e5,1e6,2e6,3e6,4e6,5e6,6e6,7e6,8e6,9e6').split(',');
while ((Date.now() - t0) / 1000 < +secs) {
  const qq = q0.slice(); let nm = tries == 0 ? 0 : 1 + Math.floor(rnd() * 3);
  const used = new Set();
  for (let i = 0; i < nm; i++) { const [, k, ni] = cheap[Math.floor(rnd() ** 2 * cheap.length)]; if (used.has(k)) continue; used.add(k); qq[k] = ni; }
  const c = b6.cost(D, P.bits, qq.map(i => L[i]));
  if (c - base > 2) continue;
  tries++;
  const s = b6.finish(P, D, qq, ths, { T, scoreOnly: 1 });
  if (s && (!bestSel || s.n < bestSel.n)) {
    bestSel = s;
    const res = b6.makeProg(P, T, s);
    console.error('try', tries, 'est+', (c - base).toFixed(2), 'payload', res.payload, 'total', res.bytes, 'th', s.th, 'tl', s.tl);
    if (res.bytes < best.bytes || !best.prog) { best = res; fs.writeFileSync(outf, res.prog); }
  }
}
if (best.prog && !fs.existsSync(outf)) fs.writeFileSync(outf, best.prog);
console.error('done tries', tries, 'best', best.bytes);
