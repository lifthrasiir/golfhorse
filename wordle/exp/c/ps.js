// per-weight-set hyperparameters (learning rate, initial weight) on top of design ib with fixed Z
const fs = require('fs');
const { col, T0, D, N } = require('./m2.js'); const { B } = require('./m.js');
const SEL = Int32Array.from(D, d => d.s.length * 2 + (d.k ? 0 : 1));
const Z = JSON.parse(fs.readFileSync(process.argv[2] || 'zib.json'));
const I = Z.map(z => 2 ** (2 - z % 11)), Bp = Z.map(z => 3 ** (5 - z / 11));
function cost(feats, P) {
  const n = feats.length, cols = feats.map(col);
  const cnt = cols.map(c => new Float64Array(2 * c.n));
  const wts = new Float64Array(10 * n); for (let s = 0; s < 10; s++) wts.fill(P.w0[s], s * n, s * n + n);
  const lg = new Float64Array(n), ix = new Int32Array(n);
  let bits = 0;
  for (let i = 0; i < N; i++) {
    const s = SEL[i], o = s * n; let t = 1;
    for (let j = 0; j < n; j++) {
      const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k;
      const y = (c[k] * I[j] + P.A) / (c[k + 1] + Bp[j]);
      lg[j] = Math.log(y); t *= y ** wts[o + j];
    }
    const p = 1 / (1 + t), b = B[i];
    bits -= Math.log2(b ? p : 1 - p);
    const r = (b - p) * P.lr[s];
    for (let j = 0; j < n; j++) { wts[o + j] -= r * lg[j]; cnt[j][ix[j] + b]++; }
  }
  return bits / Math.log2(144);
}
const P = { w0: Array(10).fill(.04), lr: Array(10).fill(1 / 900), A: 1 / 6 };
let best = cost(T0, P); console.log('base', best.toFixed(2));
for (const [key, f] of [['A', 1.5], ['A', 1 / 1.5]]) { const old = P.A; P.A = old * f; const c = cost(T0, P); console.log('A', P.A.toFixed(3), c.toFixed(2)); P.A = old; }
for (const st of [2, 1.41, 1.19]) {
  for (const key of ['lr', 'w0']) for (let j = 0; j < 10; j++) for (const f of [st, 1 / st]) {
    for (;;) { const old = P[key][j]; P[key][j] = old * f; const c = cost(T0, P); if (c < best - 0.005) best = c; else { P[key][j] = old; break; } }
  }
  console.log('step', st, best.toFixed(2));
}
console.log('lr', P.lr.map(x => +(1 / x).toPrecision(3)).join(' ')); console.log('w0', P.w0.map(x => +x.toPrecision(3)).join(' '));
