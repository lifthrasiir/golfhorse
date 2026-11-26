// Fast replica of the count-mixing model over the DFS trie walk (2026-11-26 round 2).
// A feature is [v, aux]: v in [0,243) is the base-3 context family (flag p0 p1 p2 p3); aux is a '+'-joined token list.
// Tokens: noc (drop the candidate letter), cv (class of c instead of c), or any AUX name (appended to the key).
const fs = require('fs');
const W = fs.readFileSync(__dirname + '/../../wordle.txt', 'utf8').trim().split('\n');
const Y = process.env.Y || 'uoaieysbdrnltcfmphxwgkzjvq';
const PERM = (process.env.PERM || '01234').split('').map(Number);
const WP = W.map(w => PERM.map(i => w[i]).join(''));
const pre = [0, 1, 2, 3, 4, 5].map(n => new Set(WP.map(w => w.slice(0, n))));
const D = [];
let L = '';
(function rec(s, pk, pq, anc) {
  let k = 0, q, q2, q1;
  for (const c of Y) {
    const b = pre[s.length + 1].has(s + c) ? 1 : 0;
    D.push({ s, c, k, q, q2, q1, b, L, pk, pq, anc });
    if (b) { if (s.length < 4) rec(s + c, k, q, [...anc, k]); else L = s + c; k++; q2 = q; q = c; q1 = q1 || c; }
  }
})('', 0, undefined, []);
const N = D.length, B = Int8Array.from(D, d => d.b);
const V = x => Y.search(x) < 6;
const has = t => pre[t.length].has(t);
const nch = new Map(); for (let n = 0; n < 5; n++) for (const p of pre[n + 1]) { const u = p.slice(0, -1); nch.set(u, (nch.get(u) || 0) + 1); }
const SELS = {
  dk: d => d.s.length * 2 + (d.k ? 0 : 1),
  d: d => d.s.length,
  dk3: d => d.s.length * 3 + Math.min(d.k, 2),
  dkv: d => (d.s.length * 2 + (d.k ? 0 : 1)) * 2 + V(d.c),
  dkr: d => (d.s.length * 2 + (d.k ? 0 : 1)) * 2 + d.s.includes(d.c),
  dkl: d => (d.s.length * 2 + (d.k ? 0 : 1)) * 2 + (d.s.length ? V(d.s[d.s.length - 1]) : 0),
};
const SELC = {}; const gsel = n => SELC[n] || (SELC[n] = Int32Array.from(D, SELS[n]));
const AUX = {
  eq: ({ s, c }) => [...s].map(x => +(x == c)).join(''),
  eqa: ({ s, c }) => +s.includes(c),
  eql: ({ s, c }) => s.lastIndexOf(c) - s.length,
  eqn: ({ s, c }) => [...s].filter(x => x == c).length,
  dbl: ({ s }) => new Set(s).size - s.length,
  q: ({ q }) => q, k: ({ k }) => k,
  q2: ({ q2 }) => q2, q1: ({ q1 }) => q1,
  k1: ({ k }) => Math.min(k, 1), k2: ({ k }) => Math.min(k, 2), k3: ({ k }) => Math.min(k, 3),
  L0: ({ s, L }) => L[s.length], L1: ({ s, L }) => L[s.length + 1], Lr: ({ s, L }) => L.slice(s.length),
  Lm: ({ s, L }) => L[s.length - 1], // last word's letter at the parent position (== last letter of s iff same subtree)
  Lc: ({ s, L }) => { let i = 0; while (i < s.length && L[i] == s[i]) i++; return s.length - i; }, // how far back the last word diverges
  L0v: ({ s, L }) => L[s.length] && V(L[s.length]),
  pk: ({ pk }) => pk, pk3: ({ pk }) => Math.min(pk, 3), pq: ({ pq }) => pq,
  anc: ({ anc }) => anc.join(), ank: ({ anc, k }) => anc.reduce((a, b) => a + b, k),
  psc: ({ s, c, pq }) => s.length && pq ? +has(s.slice(0, -1) + pq + c) : 2,
  psn: ({ s, pq }) => s.length && pq ? nch.get(s.slice(0, -1) + pq) : -1,
  ci: ({ c }) => Y.indexOf(c), ci2: ({ c }) => Y.indexOf(c) >> 1, ci4: ({ c }) => Y.indexOf(c) >> 2, ci8: ({ c }) => Y.indexOf(c) >> 3,
  vc: ({ s }) => [...s].filter(V).length,
  d: ({ s }) => s.length,
  // DFS-visible: has s minus position i plus c been output/visited already (as a prefix, lexicographically earlier in Y order)
};
const colCache = new Map();
function col([v, a]) {
  const id0 = v + '/' + a; if (colCache.has(id0)) return colCache.get(id0);
  const dg = v.toString(3).padStart(5, '0'), tk = a ? a.split('+') : [];
  const noc = tk.includes('noc'), cv = tk.includes('cv'), fs2 = tk.filter(t => t != 'noc' && t != 'cv').map(t => { if (!AUX[t]) throw 'aux ' + t; return AUX[t]; });
  const m = new Map(), out = new Int32Array(N);
  for (let i = 0; i < N; i++) {
    const d = D[i], { s, c, k, q } = d;
    let key = [...s].map((x, j) => [, V(x), x][dg[j + 1]]) + (noc ? '' : cv ? V(c) : c) + [, q, k][dg[0]];
    for (const f of fs2) key += '#' + f(d);
    let id = m.get(key); if (id === undefined) m.set(key, id = m.size); out[i] = id;
  }
  out.n = m.size; colCache.set(id0, out); return out;
}
function cost(feats, { w0 = .04, lr = 900, pri = .2, inc = 6, sel = 'dk', lv, B: base = 141, pr0 = 1, wout, pout } = {}) {
  const SEL = gsel(sel);
  const n = feats.length, cols = feats.map(col);
  const cnt = cols.map(c => new Float64Array(2 * c.n));
  const wts = new Float64Array(400 * n).fill(w0);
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
    if (pout) pout[i] = p;
    const e = -Math.log2(b ? p : 1 - p); bits += e; if (lv) lv[D[i].s.length * 2 + b] += e;
    for (let j = 0; j < n; j++) { wts[o + j] -= (b - p) * lg[j] / lr; cnt[j][ix[j] + b] += inc; }
  }
  if (wout) wout.w = wts;
  return bits / Math.log2(base);
}
const T0 = [[0,""],[44,""],[49,""],[178,""],[2,""],[53,""],[66,""],[8,""],[41,""],[212,""],[80,""],[1,""],[152,""],[74,""],[89,""],[242,""],[5,""],[82,""],[161,""],[121,""],[164,""],[86,""],[80,"noc"],[75,"noc"],[197,"noc"]];
module.exports = { cost, col, D, N, T0, AUX, Y, W, B };
if (require.main === module) { console.time('t'); console.log('base', cost(T0).toFixed(2)); console.timeEnd('t'); }
