// per-feature hyperparameters, finer coordinate descent. node pf2.js feats.json out.json [keys] [start.json]
const fs = require('fs');
const { col, T0, D, N } = require('./m2.js'); const { B } = require('./m.js');
const SEL = Int32Array.from(D, d => d.s.length * 2 + (d.k ? 0 : 1));
function cost(feats, P, { lr = 900 } = {}) {
  const n = feats.length, cols = feats.map(col);
  const cnt = cols.map(c => new Float64Array(2 * c.n));
  const wts = new Float64Array(10 * n); for (let s = 0; s < 10; s++) for (let j = 0; j < n; j++) wts[s * n + j] = P.w0[j];
  const lg = new Float64Array(n), ix = new Int32Array(n);
  let bits = 0;
  for (let i = 0; i < N; i++) {
    const o = SEL[i] * n; let t = 1;
    for (let j = 0; j < n; j++) {
      const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k;
      const y = ((c[k] + P.a0[j]) / (c[k + 1] + P.a1[j])) ** P.sc[j];
      lg[j] = Math.log(y); t *= y ** wts[o + j];
    }
    const p = 1 / (1 + t), b = B[i];
    bits -= Math.log2(b ? p : 1 - p);
    for (let j = 0; j < n; j++) { wts[o + j] -= (b - p) * lg[j] / lr * P.lm[j]; cnt[j][ix[j] + b] += b ? P.i1[j] : P.i0[j]; }
  }
  return bits / Math.log2(144);
}
module.exports = { cost };
if (require.main === module) {
  const F = process.argv[2] == '-' ? T0 : JSON.parse(fs.readFileSync(process.argv[2]));
  const n = F.length;
  let P = { w0: Array(n).fill(.04), a0: Array(n).fill(1), a1: Array(n).fill(.2), i0: Array(n).fill(6), i1: Array(n).fill(6), lm: Array(n).fill(1) };
  if (process.argv[5]) P = JSON.parse(fs.readFileSync(process.argv[5])); P.sc = P.sc || Array(n).fill(1);
  const keys = (process.argv[4] || 'a0,a1,i0').split(',');
  let best = cost(F, P); console.log('base', best.toFixed(2));
  for (const st of [2, 2, 1.41, 1.41, 1.19, 1.19]) {
    for (const key of keys) for (let j = 0; j < n; j++) for (const f of [st, 1 / st]) {
      for (;;) { const old = P[key][j]; P[key][j] = old * f; const c = cost(F, P); if (c < best - 0.005) best = c; else { P[key][j] = old; break; } }
    }
    console.log('step', st, best.toFixed(2)); fs.writeFileSync(process.argv[3], JSON.stringify(P));
  }
  for (const k of keys) console.log(k, P[k].map(x => +x.toPrecision(3)).join(' '));
}
