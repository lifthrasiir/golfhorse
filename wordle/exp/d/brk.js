// per-depth / per-bit cost breakdown of the current model
const { st0, D, N } = require('./r.js');
const { col } = require('../c/m2.js'); const { B } = require('../c/m.js');
const st = st0, n = st.feats.length, cols = st.feats.map(col);
const cnt = cols.map(c => new Float64Array(2 * c.n));
const I = st.Z.map(z => 2 ** (2 - z % 11)), A1 = st.Z.map(z => 3 ** (5 - z / 11));
const wts = new Float64Array(10 * n).fill(.04), lg = new Float64Array(n), ix = new Int32Array(n);
const lv = {}; const add = (k, e) => lv[k] = (lv[k] || 0) + e;
for (let i = 0; i < N; i++) {
  const d = D[i], o = (d.s.length * 2 + !d.k) * n; let t = 1;
  for (let j = 0; j < n; j++) { const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k; const y = (c[k] * I[j] + .2) / (c[k + 1] + A1[j]); lg[j] = Math.log(y); t *= y ** wts[o + j]; }
  const p = 1 / (1 + t), b = B[i], e = -Math.log2(b ? p : 1 - p) / Math.log2(144);
  add('d' + d.s.length + 'b' + b, e); add('d' + d.s.length, e); add('n' + d.s.length, 1); add('ones' + d.s.length, b);
  for (let j = 0; j < n; j++) { wts[o + j] -= (b - p) * lg[j] / 800; cnt[j][ix[j] + b]++; }
}
for (const k of Object.keys(lv).sort()) console.log(k, lv[k].toFixed(1));
