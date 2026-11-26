// Extended family on top of m.js. A feature is a string "cm/flag/pppp":
//   cm: 0 no candidate letter, 1 the letter c, 2 the class of c
//   flag: '' or an AUX name (q, k, q1, Lc, ...)
//   p: per position 0 ignored, 1 class, 2 exact letter, 3 "equals c"
const m = require('./m.js'); const { D, N, AUX, Y, B } = m;
const V = x => Y.search(x) < 6;
const colCache = new Map();
function col(sp) {
  if (colCache.has(sp)) return colCache.get(sp);
  const [cm, fl, ps] = sp.split('/'); const f = fl ? AUX[fl] : null; if (fl && !f) throw 'aux ' + fl;
  const mp = new Map(), out = new Int32Array(N);
  for (let i = 0; i < N; i++) {
    const d = D[i], { s, c } = d;
    let key = cm + '|';
    for (let j = 0; j < s.length; j++) { const x = s[j], o = ps[j]; key += (o == 0 ? '' : o == 1 ? V(x) : o == 2 ? x : x == c) + ','; }
    key += cm == 1 ? c : cm == 2 ? V(c) : '';
    if (f) key += '#' + f(d);
    let id = mp.get(key); if (id === undefined) mp.set(key, id = mp.size); out[i] = id;
  }
  out.n = mp.size; colCache.set(sp, out); return out;
}
const SEL = Int32Array.from(D, d => d.s.length * 2 + (d.k ? 0 : 1));
function cost(feats, { w0 = .04, lr = 900, pri = .2, inc = 6, pr0 = 1 } = {}) {
  const n = feats.length, cols = feats.map(col);
  const cnt = cols.map(c => new Float64Array(2 * c.n));
  const wts = new Float64Array(10 * n).fill(w0);
  const lg = new Float64Array(n), ix = new Int32Array(n);
  let bits = 0;
  for (let i = 0; i < N; i++) {
    const o = SEL[i] * n; let t = 1;
    for (let j = 0; j < n; j++) {
      const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k;
      const y = (c[k] + pr0) / (c[k + 1] + pri);
      lg[j] = Math.log(y); t *= y ** wts[o + j];
    }
    const p = 1 / (1 + t), b = B[i];
    bits -= Math.log2(b ? p : 1 - p);
    for (let j = 0; j < n; j++) { wts[o + j] -= (b - p) * lg[j] / lr; cnt[j][ix[j] + b] += inc; }
  }
  return bits / Math.log2(144);
}
const conv = ([v, a]) => { const dg = v.toString(3).padStart(5, '0'); return (a == 'noc' ? 0 : 1) + '/' + ['', 'q', 'k'][dg[0]] + '/' + dg.slice(1); };
const T0 = m.T0.map(conv);
module.exports = { cost, col, T0, conv, D, N };
if (require.main === module) console.log(cost(T0).toFixed(2), JSON.stringify(T0));
