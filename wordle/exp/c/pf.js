// per-feature hyperparameters: coordinate descent over small option sets
const { col, T0, D, N } = require('./m2.js'); const { B } = require('./m.js');
const SEL = Int32Array.from(D, d => d.s.length * 2 + (d.k ? 0 : 1));
const DEP = Int32Array.from(D, d => d.s.length);
function cost(feats, P, { lr = 900, lrd } = {}) {
  const n = feats.length, cols = feats.map(col);
  const cnt = cols.map(c => new Float64Array(2 * c.n));
  const wts = new Float64Array(10 * n); for (let s = 0; s < 10; s++) for (let j = 0; j < n; j++) wts[s * n + j] = P.w0[j];
  const lg = new Float64Array(n), ix = new Int32Array(n);
  let bits = 0;
  for (let i = 0; i < N; i++) {
    const o = SEL[i] * n; let t = 1;
    for (let j = 0; j < n; j++) {
      const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k;
      const y = (c[k] + P.a0[j]) / (c[k + 1] + P.a1[j]);
      lg[j] = Math.log(y); t *= y ** wts[o + j];
    }
    const p = 1 / (1 + t), b = B[i];
    bits -= Math.log2(b ? p : 1 - p);
    const r = lrd ? lrd[DEP[i]] : lr;
    for (let j = 0; j < n; j++) { wts[o + j] -= (b - p) * lg[j] / r * P.lm[j]; cnt[j][ix[j] + b] += b ? P.i1[j] : P.i0[j]; }
  }
  return bits / Math.log2(144);
}
const n = T0.length;
const P = { w0: Array(n).fill(.04), a0: Array(n).fill(1), a1: Array(n).fill(.2), i0: Array(n).fill(6), i1: Array(n).fill(6), lm: Array(n).fill(1) };
let best = cost(T0, P); console.log('base', best.toFixed(2));
const OPT = { w0: [.5, 2], a0: [.5, 2], a1: [.5, 2], i0: [.5, 2], i1: [.5, 2], lm: [.5, 2] };
for (const key of (process.argv[2] || 'w0,a0,a1,i0,i1,lm').split(',')) {
  const b0 = best;
  for (let pass = 0; pass < 2; pass++) for (let j = 0; j < n; j++) for (const f of OPT[key]) {
    const old = P[key][j]; P[key][j] = old * f; const c = cost(T0, P);
    if (c < best - 0.01) best = c; else P[key][j] = old;
  }
  console.log(key, (best - b0).toFixed(2), JSON.stringify(P[key].map(x => +(x / P[key].reduce((a, b) => a + b) * n).toFixed(2))));
}
console.log('final', best.toFixed(2));
