// Worker: exact replica of the decoder model (exp/d/jo3.js) with per-job lr/a0/w0. message {feats, Z, Y, lr?, a0?, w0?} -> data bytes
const { parentPort } = require('worker_threads');
const fs = require('fs');
const W = fs.readFileSync(__dirname + '/../../wordle.txt', 'utf8').trim().split('\n');
const pre = [1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n))));
let Y, D, N, Bt, cache = new Map();
const setY = y => { Y = y; D = []; (function rec(s) { let k = 0, q; for (const c of Y) { const b = pre[s.length].has(s + c) ? 1 : 0; D.push({ s, c, k, q, b }); if (b) { if (s.length < 4) rec(s + c); k++; q = c; } } })(''); N = D.length; Bt = Int8Array.from(D, d => d.b); cache = new Map(); };
const CLS = +(process.env.CLS || 6), V = x => Y.search(x) < CLS;
const col = sp => { let o = cache.get(sp); if (o) return o;
  const m = new Map(); o = new Int32Array(N);
  for (let i = 0; i < N; i++) { const d = D[i], el = [d.c, d.q, d.k, ...d.s]; let key = '';
    for (let j = 0; j < el.length; j++) { const x = el[j], g = sp[j]; key += (g == 0 ? x : g == 1 ? V(x) : '') + ','; }
    let id = m.get(key); if (id === undefined) m.set(key, id = m.size); o[i] = id; }
  o.n = m.size; if (cache.size > 300) cache.clear(); cache.set(sp, o); return o; };
const SEL = process.env.SEL ? eval(process.env.SEL) : d => d.s.length * 2 + !d.k;
const cost = (feats, Z, LR = 650, A0 = .2, W0 = .04) => {
  const n = feats.length, cols = feats.map(col), cnt = cols.map(c => new Float64Array(2 * c.n));
  const I = Z.map(z => 2 ** (2 - z % 11)), A1 = Z.map(z => 3 ** (5 - z / 11));
  const wts = new Float64Array(200 * n).fill(W0), lg = new Float64Array(n), ix = new Int32Array(n);
  let bits = 0;
  for (let i = 0; i < N; i++) { const d = D[i], o = SEL(d) * n; let t = 1;
    for (let j = 0; j < n; j++) { const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k; const y = (c[k] * I[j] + A0) / (c[k + 1] + A1[j]); lg[j] = Math.log(y); t *= y ** wts[o + j]; }
    const p = 1 / (1 + t), b = Bt[i]; bits -= Math.log2(b ? p : 1 - p);
    for (let j = 0; j < n; j++) { wts[o + j] -= (b - p) * lg[j] / LR; cnt[j][ix[j] + b]++; } }
  return bits / Math.log2(144);
};
parentPort.on('message', j => { if (j.Y !== Y) setY(j.Y); parentPort.postMessage(cost(j.feats, j.Z, j.lr, j.a0, j.w0)); });
