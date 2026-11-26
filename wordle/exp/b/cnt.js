// Count-first variant: per node, first code the child count n via unary decisions "n>j" (pseudo-letter '#'+j),
// then the bitmap with r = remaining children known; decisions are skipped once r==0 or r==letters left.
const fs = require('fs');
const W = fs.readFileSync(__dirname + '/../../wordle.txt', 'utf8').trim().split('\n');
const Y = process.env.Y || 'uoaieynsbdrltcfmphxwgkzjvq';
const pre = [0, 1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n))));
const V = x => Y.search(x) < 6;
const has = t => pre[t.length].has(t);
const MODE = process.env.CM || 'full'; // full: skip after r==0; none: plain bitmap (sanity)
const D = [];
let P = [''];
for (let L = 0; L < 5; L++) {
  const nx = [];
  for (const s of P) {
    const ch = [...Y].filter(c => has(s + c)), n = ch.length;
    if (MODE != 'none') for (let j = 1; j < 26; j++) { const b = n > j ? 1 : 0; D.push({ s, c: '#' + j, k: j, q: undefined, b, r: -1, cnt: 1 }); if (!b) break; }
    let k = 0, q, r = n;
    Y.split('').forEach((c, idx) => {
      const left = 26 - idx, b = has(s + c) ? 1 : 0;
      if (MODE == 'none' || (r > 0 && r < left)) D.push({ s, c, k, q, b, r, left, cnt: 0 });
      if (b) { nx.push(s + c); k++; q = c; r--; }
    });
  }
  P = nx;
}
const N = D.length, B = Int8Array.from(D, d => d.b);
const SELS = {
  dk: d => d.cnt ? 10 + d.s.length : d.s.length * 2 + (d.k ? 0 : 1),
  dr: d => d.cnt ? 10 + d.s.length : d.s.length * 3 + Math.min(d.r, 3) - 1,
};
const SELC = {}; const gsel = n => SELC[n] || (SELC[n] = Int32Array.from(D, SELS[n]));
const AUX = {
  '': () => '',
  r: d => d.r, r3: d => Math.min(d.r, 3), rl: d => d.r + ',' + d.left,
  rf: d => (d.r / d.left * 8 | 0),
  del0: ({ s, c }) => s.length > 1 ? +has(s.slice(1) + c) : 2,
};
const colCache = new Map();
function col([v, a]) {
  const id0 = v + '/' + a; if (colCache.has(id0)) return colCache.get(id0);
  const dg = v.toString(3).padStart(5, '0'), f = AUX[a];
  const m = new Map(), out = new Int32Array(N);
  for (let i = 0; i < N; i++) {
    const d = D[i], { s, c, k, q } = d;
    const key = [...s].map((x, j) => [, V(x), x][dg[j + 1]]) + c + [, q, k][dg[0]] + '#' + (d.cnt ? '' : f(d));
    let id = m.get(key); if (id === undefined) m.set(key, id = m.size); out[i] = id;
  }
  out.n = m.size; colCache.set(id0, out); return out;
}
function cost(feats, { w0 = .04, lr = 800, pri = .2, inc = 6, sel = 'dk', lv, cpri } = {}) {
  const SEL = gsel(sel);
  const n = feats.length, cols = feats.map(col);
  const cnt = cols.map(c => new Float64Array(2 * c.n));
  const wts = new Float64Array(40 * n).fill(w0);
  const lg = new Float64Array(n), ix = new Int32Array(n);
  let bits = 0;
  for (let i = 0; i < N; i++) {
    const o = SEL[i] * n; let t = 1; const pr = D[i].cnt && cpri ? cpri : pri;
    for (let j = 0; j < n; j++) {
      const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k;
      const y = (c[k] + 1) / (c[k + 1] + pr);
      lg[j] = Math.log(y); t *= y ** wts[o + j];
    }
    const p = 1 / (1 + t), b = B[i];
    const e = -Math.log2(b ? p : 1 - p); bits += e; if (lv) lv[D[i].s.length * 2 + D[i].cnt] += e;
    for (let j = 0; j < n; j++) { wts[o + j] -= (b - p) * lg[j] / lr; cnt[j][ix[j] + b] += inc; }
  }
  return bits / Math.log2(141);
}
const T0 = [0, 44, 49, 178, 2, 53, 66, 8, 41, 212, 80, 1, 152, 74, 89, 242, 5, 82, 161, 181, 122, 121, 164, 86].map(v => [v, '']);
module.exports = { cost, col, D, N, T0, AUX };
if (require.main === module) {
  console.log(N);
  for (const [nm, f, o] of [['T0', T0, {}], ['T0+r', [...T0, [0, 'r']], {}], ['T0+rl', [...T0, [0, 'rl']], {}], ['T0+r,dr', [...T0, [0, 'r']], { sel: 'dr' }]]) {
    const lv = Array(10).fill(0); const c = cost(f, { ...o, lv }); console.log(nm, c.toFixed(1), lv.map(x => (x / 7.14).toFixed(0)).join(' '));
  }
}
