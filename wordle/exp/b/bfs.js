// Fast replica of the count-mixing model over a level-order (BFS) trie walk.
// A feature is [v, aux]: v in [0,243) is the old base-3 context family; aux names an extra key from lower levels (or '').
const fs = require('fs');
const W = fs.readFileSync(__dirname + '/../../wordle.txt', 'utf8').trim().split('\n');
const Y = process.env.Y || 'uoaieynsbdrltcfmphxwgkzjvq';
const pre = [0, 1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n))));
const D = [];
let P = [''];
for (let L = 0; L < 5; L++) {
  const nx = [];
  if (process.env.ORD == "col" && L >= +(process.env.COLMIN || 0)) { const K = P.map(_ => 0), Q = P.map(_ => undefined); for (const c of Y) P.forEach((s, i) => { const b = pre[L + 1].has(s + c) ? 1 : 0; D.push({ s, c, k: K[i], q: Q[i], b }); if (b) { nx.push(s + c); K[i]++; Q[i] = c; } }); nx.sort((a, b) => a < b ? -1 : 1); }
  else for (const s of P) { let k = 0, q; for (const c of Y) { const b = pre[L + 1].has(s + c) ? 1 : 0; D.push({ s, c, k, q, b }); if (b) { nx.push(s + c); k++; q = c; } } }
  P = nx;
}
const N = D.length, B = Int8Array.from(D, d => d.b);
const SELS = {
  dk: d => d.s.length * 2 + (d.k ? 0 : 1),
  dkv: d => (d.s.length * 2 + (d.k ? 0 : 1)) * 2 + V(d.c),
  dc: d => d.s.length * 26 + Y.indexOf(d.c),
  dkc: d => (d.s.length * 2 + (d.k ? 0 : 1)) * 26 + Y.indexOf(d.c),
  dk3: d => d.s.length * 3 + Math.min(d.k, 2),
  dkb: d => (d.s.length * 2 + (d.k ? 0 : 1)) * 3 + Math.min(2, Y.indexOf(d.c) / 9 | 0),
  d: d => d.s.length,
};
const SELC = {};
const gsel = n => SELC[n] || (SELC[n] = Int32Array.from(D, SELS[n]));
const V = x => Y.search(x) < 6;
const has = (t) => pre[t.length].has(t);
// number of children of a prefix (known for lower levels)
const nch = new Map(); for (let n = 0; n < 5; n++) for (const p of pre[n + 1]) { const u = p.slice(0, -1); nch.set(u, (nch.get(u) || 0) + 1); }
const YM = t => [...t].map(x => String.fromCharCode(97 + Y.indexOf(x))).join("");
const kn = (t, cur) => has(t) && YM(t) < YM(cur); // t decoded before decision cur in DFS preorder
const AUX = {
  '': () => '',
  K: () => '',
  noc: () => 'n',
  cv: () => 'v',
  cb: () => 'b',
  Kc: () => '',
  sh1: ({ s, c }) => s.length ? +has(s.slice(1) + c) : 2,            // shifted: s[1:]+c is a prefix
  sh2: ({ s, c }) => s.length > 1 ? +has(s.slice(2) + c) : 2,
  sib: ({ s, c }) => s.length ? +has(s.slice(0, -1) + c) : 2,        // s with last letter replaced by c
  sibn: ({ s }) => s.length ? nch.get(s.slice(0, -1)) : 0,           // sibling count of s
  sibn4: ({ s }) => s.length ? Math.min(4, nch.get(s.slice(0, -1)) >> 1) : 0,
  del: ({ s, c }) => [...s].map((_, i) => +has(s.slice(0, i) + s.slice(i + 1) + c)).join(''), // each deletion
  del0: ({ s, c }) => s.length > 1 ? +has(s.slice(0, 0) + s.slice(1) + c) : 2,
  dsum: ({ s, c }) => [...s].reduce((a, _, i) => a + has(s.slice(0, i) + s.slice(i + 1) + c), 0),
  // substitution neighbours: number of i such that some prefix equals s with position i replaced and ... (density)
  pdel0: ({ s, c }) => s.length > 1 ? +kn(s.slice(1) + c, s + c) : 2,
  pdel: ({ s, c }) => [...s].map((_, i) => +kn(s.slice(0, i) + s.slice(i + 1) + c, s + c)).join(""),
  psib: ({ s, c }) => s.length ? +kn(s.slice(0, -1) + c, s + c) : 2,
  pdsum: ({ s, c }) => [...s].reduce((a, _, i) => a + kn(s.slice(0, i) + s.slice(i + 1) + c, s + c), 0),
  rep: ({ s, c }) => +s.includes(c),
  repi: ({ s, c }) => s.indexOf(c),
  vc: ({ s }) => [...s].filter(V).length,
  sh1d: ({ s, c }) => s.length ? +has(s.slice(1) + c) + [...s].map((_, i) => +has(s.slice(0, i) + s.slice(i + 1) + c)).join("") : 2,
  nb: ({ s }) => { let n = 0; for (let i = 0; i < s.length; i++) for (const x of Y) if (x != s[i] && has(s.slice(0, i) + x + s.slice(i + 1))) n++; return Math.min(n, 15); },
};
const colCache = new Map();
function col([v, a]) {
  const id0 = v + '/' + a; if (colCache.has(id0)) return colCache.get(id0);
  const dg = v.toString(3).padStart(5, '0'), f = AUX[a];
  const m = new Map(), out = new Int32Array(N);
  for (let i = 0; i < N; i++) {
    const d = D[i], { s, c, k, q } = d;
    const key = a == 'K' ? 'K' : a == 'Kc' ? c : [...s].map((x, j) => [, V(x), x][dg[j + 1]]) + (a == 'noc' ? '' : a == 'cv' ? V(c) : a == 'cb' ? Y.indexOf(c) >> 2 : c) + [, q, k][dg[0]] + '#' + f(d);
    let id = m.get(key); if (id === undefined) m.set(key, id = m.size); out[i] = id;
  }
  out.n = m.size; colCache.set(id0, out); return out;
}
function cost(feats, { w0 = .04, lr = 800, pri = .2, inc = 6, sel = "dk", lv: opts_lv, prid, anneal = 0, incd, w0s: opts_w0, wout: opts_wout, lrd, prf } = {}) {
  const DEP = Int32Array.from(D, d => d.s.length); let nupd = new Float64Array(2000);
  const SEL = gsel(sel);
  const n = feats.length, cols = feats.map(col);
  const cnt = cols.map(c => new Float64Array(2 * c.n));
  const wts = opts_w0 ? Float64Array.from(opts_w0) : new Float64Array(2000 * n).fill(w0); if (opts_wout) opts_wout.w = wts;
  const lg = new Float64Array(n), ix = new Int32Array(n);
  let bits = 0;
  for (let i = 0; i < N; i++) {
    const o = SEL[i] * n; let t = 1;
    for (let j = 0; j < n; j++) {
      const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k;
      const y = (c[k] + 1) / (c[k + 1] + (prf ? prf[j] : prid ? prid[DEP[i]] : pri));
      lg[j] = Math.log(y); t *= y ** wts[o + j];
    }
    const p = 1 / (1 + t), b = B[i];
    { const e = -Math.log2(b ? p : 1 - p); bits += e; if (opts_lv) opts_lv[D[i].s.length * 2 + b] += e; }
    for (let j = 0; j < n; j++) { wts[o + j] -= (b - p) * lg[j] / (lrd ? lrd[DEP[i]] : lr) * (anneal ? anneal[0] / (1 + nupd[SEL[i]] / anneal[1]) ** anneal[2] : 1); cnt[j][ix[j] + b] += incd ? incd[DEP[i]] : inc; }
    nupd[SEL[i]]++;
  }
  return bits / Math.log2(141);
}
const T0 = [0,44,49,178,2,53,66,8,41,212,80,1,152,74,89,242,5,82,161,181,122,121,164,86].map(v => [v, ""]);
module.exports = { cost, col, D, N, T0, AUX };
if (require.main === module) {
  console.log('base', cost(T0).toFixed(1));
}
