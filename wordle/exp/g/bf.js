// Worker: fr.js model in level order (BFS), with optional lower-level aux keys. A feature is "ddddddd" or "ddddddd#aux".
// Aux keys only use the complete prefix sets of levels <= depth(s) (all known in BFS when deciding children of s).
const { parentPort } = require('worker_threads');
const fs = require('fs');
const W = fs.readFileSync(__dirname + '/../../wordle.txt', 'utf8').trim().split('\n');
const pre = [0, 1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n))));
const has = t => pre[t.length].has(t);
const nch = new Map(); for (let n = 0; n < 5; n++) for (const p of pre[n + 1]) { const u = p.slice(0, -1); nch.set(u, (nch.get(u) || 0) + 1); }
let Y, D, N, Bt, SK, cache = new Map();
const setY = (y, dfs) => { Y = y; D = [];
  if (dfs) (function rec(s) { let k = 0, q; for (const c of Y) { const b = pre[s.length + 1].has(s + c) ? 1 : 0; D.push({ s, c, k, q, b }); if (b) { if (s.length < 4) rec(s + c); k++; q = c; } } })('');
  else { let P = ['']; for (let L = 0; L < 5; L++) { const nx = []; for (const s of P) { let k = 0, q; for (const c of Y) { const b = pre[L + 1].has(s + c) ? 1 : 0; D.push({ s, c, k, q, b }); if (b) { nx.push(s + c); k++; q = c; } } } P = nx; } }
  N = D.length; Bt = Int8Array.from(D, d => d.b); SK = Int32Array.from(D, d => d.s.length * 2 + !d.k); cache = new Map(); };
const V = x => Y.search(x) < 6;
const AUX = {
  sh1: ({ s, c }) => s.length ? +has(s.slice(1) + c) : 2,
  sh2: ({ s, c }) => s.length > 1 ? +has(s.slice(2) + c) : 2,
  sib: ({ s, c }) => s.length ? +has(s.slice(0, -1) + c) : 2,
  sibn: ({ s }) => s.length ? nch.get(s.slice(0, -1)) : 0,
  sibn3: ({ s }) => s.length ? Math.min(3, nch.get(s.slice(0, -1))) : 0,
  del: ({ s, c }) => [...s].map((_, i) => +has(s.slice(0, i) + s.slice(i + 1) + c)).join(''),
  dsum: ({ s, c }) => [...s].reduce((a, _, i) => a + has(s.slice(0, i) + s.slice(i + 1) + c), 0),
  del1: ({ s, c }) => s.length > 1 ? +has(s[0] + s.slice(2) + c) : 2,
  dlast2: ({ s, c }) => s.length > 1 ? +has(s.slice(0, -2) + s.slice(-1) + c) : 2,
  nb: ({ s }) => { let n = 0; for (let i = 0; i < s.length; i++) for (const x of Y) if (x != s[i] && has(s.slice(0, i) + x + s.slice(i + 1))) n++; return Math.min(n, 15); },
  nbl: ({ s }) => { let n = 0; const i = s.length - 1; if (i < 0) return 0; for (const x of Y) if (x != s[i] && has(s.slice(0, i) + x)) n++; return Math.min(n, 9); },
  ins: ({ s, c }) => s.length ? +has(s.slice(0, -1) + c + s.slice(-1)) : 2,   // swap last two
  insk: ({ s, c }) => !s.length ? 3 : Y.indexOf(c) < Y.indexOf(s.slice(-1)) ? +has(s.slice(0, -1) + c + s.slice(-1)) : 2,   // swap last two, known only for an earlier sibling (DFS-visible)
  insu: ({ s, c }) => s.length && Y.indexOf(c) < Y.indexOf(s.slice(-1)) ? +has(s.slice(0, -1) + c + s.slice(-1)) : 0,           // same, unknown folded into 0 (a plain F lookup)
  sibck: ({ s, c }) => s.length && Y.indexOf(c) < Y.indexOf(s.slice(-1)) ? Math.min(3, nch.get(s.slice(0, -1) + c) || 0) : 9,
  cpre: ({ s, c }) => +has(s.slice(0, -1) + c),   // same as sib incl depth 0
  sibc: ({ s, c }) => s.length ? nch.get(s.slice(0, -1) + c) || 0 : 0,   // children count of sibling s[:-1]+c (if it is a prefix)
  sibc3: ({ s, c }) => s.length ? Math.min(3, nch.get(s.slice(0, -1) + c) || 0) : 0,
};
const col = sp => { let o = cache.get(sp); if (o) return o;
  const [dg, ax] = sp.split('#'), f = ax ? AUX[ax] : null;
  const m = new Map(); o = new Int32Array(N);
  for (let i = 0; i < N; i++) { const d = D[i], el = [d.c, d.q, d.k, ...d.s]; let key = '';
    for (let j = 0; j < el.length; j++) { const x = el[j], g = dg[j]; key += (g == 0 ? x : g == 1 ? V(x) : '') + ','; }
    if (f) key += '#' + f(d);
    let id = m.get(key); if (id === undefined) m.set(key, id = m.size); o[i] = id * 2; }
  o.n = m.size; if (cache.size > 600) cache.clear(); cache.set(sp, o); return o; };
const cost = (feats, Z, LR, opt) => {
  const n = feats.length, cols = feats.map(col), cnt = feats.map((f, j) => new Float64Array(2 * cols[j].n));
  const I = Z.map(z => 2 ** (2 - z % 11)), A1 = Z.map(new Function('z', 'return ' + (opt.a1e || '3**(5-z/11)')));
  const W0 = Z.map((z, j) => new Function('z', 'j', 'return ' + (opt.w0e || '.04'))(z, j));
  const EPS = +opt.lge.match(/^1-r\*\*-(.+)$/)[1];
  const wts = [], lg = new Float64Array(n), ix = new Int32Array(n);
  let bits = 0;
  for (let i = 0; i < N; i++) { const sk = SK[i]; let w = wts[sk]; if (!w) w = wts[sk] = Float64Array.from(W0); let t = 1;
    for (let j = 0; j < n; j++) { const k = cols[j][i], c = cnt[j]; ix[j] = k; const y = (c[k] * I[j] + .2) / (c[k + 1] + A1[j]); lg[j] = 1 - y ** -EPS; t *= y ** w[j]; }
    const p = 1 / (1 + t), b = Bt[i]; bits -= Math.log2(b ? p : 1 - p);
    const er = (b - p) / LR;
    for (let j = 0; j < n; j++) { w[j] -= er * lg[j]; cnt[j][ix[j] + b]++; } }
  return bits / Math.log2(144);
};
parentPort.on('message', j => { const o = j.opt || {}; const key = j.Y + !!o.dfs; if (key !== Y + !!(setY.d)) { setY(j.Y, o.dfs); setY.d = !!o.dfs; } parentPort.postMessage(cost(j.feats, j.Z, j.lr, o)); });
