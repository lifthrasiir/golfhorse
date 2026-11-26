// Replica of the current decoder model with mixer variants (2026-11-27 round).
// state {feats, Z, Y}; opts: sel (D => int), lr, c0, c1 (rate 1/lr + 1/(c0+c1*n) per weight set), w0
const fs = require('fs');
const st0 = JSON.parse(fs.readFileSync(__dirname + '/../c/final.st.json'));
process.env.Y = process.env.Y || st0.Y;
const { col, D, N } = require('../c/m2.js'); const { B } = require('../c/m.js');
const Y = process.env.Y, V = x => Y.search(x) < 6;
function cost(st, o = {}) {
  const { lr = 800, w0 = .04, c0 = 0, c1 = 0, sel = d => d.s.length * 2 + (d.k ? 0 : 1), floor = 1, a0 = .2 } = o;
  const feats = st.feats, Z = st.Z, n = feats.length, cols = feats.map(col);
  const S = Int32Array.from(D, sel); let ns = 0; for (const s of S) ns = Math.max(ns, s + 1);
  const cnt = cols.map(c => new Float64Array(2 * c.n));
  const I = Z.map(z => 2 ** (2 - z % 11)), A1 = Z.map(z => 3 ** (5 - z / 11));
  const wts = new Float64Array(ns * n).fill(w0), sn = new Float64Array(ns), lg = new Float64Array(n), ix = new Int32Array(n);
  let bits = 0;
  for (let i = 0; i < N; i++) {
    const si = S[i], o = si * n; let t = 1;
    for (let j = 0; j < n; j++) {
      const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k;
      const y = (c[k] * I[j] + a0) / (c[k + 1] + A1[j]);
      lg[j] = Math.log(y); t *= y ** wts[o + j];
    }
    const p = 1 / (1 + t), b = B[i];
    bits -= Math.log2(b ? p : 1 - p);
    let r = floor / lr; if (c0) r += 1 / (c0 + c1 * sn[si]++);
    for (let j = 0; j < n; j++) { wts[o + j] -= (b - p) * lg[j] * r; cnt[j][ix[j] + b]++; }
  }
  return bits / Math.log2(144);
}
module.exports = { cost, st0, D, N, V, Y };
if (require.main === module) { console.time('t'); console.log(cost(st0).toFixed(2)); console.timeEnd('t'); }
