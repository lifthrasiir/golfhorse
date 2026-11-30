// Fast worker replica of the current decoder model only: w0 = j/W0D (opt.w0e 'j/N'), update (b-p)*(1-r**-EPS)/lr (opt.lge '1-r**-EPS').
// message {feats, Z, Y, lr, opt} -> data bytes. Same as r.js for those options (counts shared only per context, like r.js default).
const { parentPort } = require('worker_threads');
const fs = require('fs');
const W = fs.readFileSync(__dirname + '/../../wordle.txt', 'utf8').trim().split('\n');
const pre = [1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n))));
let Y, D, N, Bt, SK, cache = new Map();
const setY = y => { Y = y; D = []; (function rec(s) { let k = 0, q; for (const c of Y) { const b = pre[s.length].has(s + c) ? 1 : 0; D.push({ s, c, k, q, b }); if (b) { if (s.length < 4) rec(s + c); k++; q = c; } } })('');
  N = D.length; Bt = Int8Array.from(D, d => d.b); SK = Int32Array.from(D, d => d.s.length * 2 + !d.k); cache = new Map(); };
let V = x => Y.search(x) < 6, CLS = '';
const col = sp => { let o = cache.get(sp); if (o) return o;
  const m = new Map(); o = new Int32Array(N);
  for (let i = 0; i < N; i++) { const d = D[i], el = [d.c, d.q, d.k, ...d.s]; let key = '';
    for (let j = 0; j < el.length; j++) { const x = el[j], g = sp[j]; key += (g == 0 ? x : g == 1 ? V(x) : '') + ','; }
    let id = m.get(key); if (id === undefined) m.set(key, id = m.size); o[i] = id * 2; }
  o.n = m.size; if (cache.size > 600) cache.clear(); cache.set(sp, o); return o; };
const cost = (feats, Z, LR, opt) => {
  const n = feats.length, cols = feats.map(col), cnt = feats.map((f, j) => new Float64Array(2 * cols[j].n));
  const I = Z.map(new Function('z', 'return ' + (opt.ie || '2**(2-z%11)'))), A1 = Z.map(new Function('z', 'return ' + (opt.a1e || '3**(5-z/11)'))), A0 = opt.a0e ? Z.map((z, j) => new Function('z', 'j', 'return ' + opt.a0e)(z, j)) : Z.map(_ => .2);
  const W0 = Z.map((z, j) => new Function('z', 'j', 'return ' + (opt.w0e || '.04'))(z, j));
  const EPS = +opt.lge.match(/^1-r\*\*-(.+)$/)[1];
  const wts = [], lg = new Float64Array(n), ix = new Int32Array(n);
  let bits = 0;
  const SEL = opt.sel ? new Function('d', 'return ' + opt.sel) : null, W0F = opt.w0f ? new Function('z', 'j', 'd', 'f', 'return ' + opt.w0f) : null, LAZY = opt.lazy, T0 = opt.t0 || 1; let per = null, pw = null;
  for (let i = 0; i < N; i++) { const sk = SEL ? SEL(D[i]) : SK[i]; let w = wts[sk]; let fresh = !w; if (!w) w = wts[sk] = W0F ? Float64Array.from(Z, (z, j) => W0F(z, j, sk >> 1, sk & 1)) : Float64Array.from(W0); if (LAZY && per && (LAZY == 2 || !fresh)) { const u = LAZY == 2 ? pw : w; for (let j = 0; j < n; j++) u[j] -= per * lg[j]; } pw = w; let t = T0;
    for (let j = 0; j < n; j++) { const k = cols[j][i], c = cnt[j]; ix[j] = k; const y = (c[k] * I[j] + A0[j]) / (c[k + 1] + A1[j]); lg[j] = 1 - y ** -EPS; t *= y ** w[j]; }
    const p = 1 / (1 + t), b = Bt[i]; bits -= Math.log2(b ? p : 1 - p);
    const er = (b - p) / LR;
    if (LAZY) per = er; for (let j = 0; j < n; j++) { if (!LAZY) w[j] -= er * lg[j]; cnt[j][ix[j] + b]++; } }
  return bits / Math.log2(144);
};
parentPort.on('message', j => { if (j.Y !== Y) setY(j.Y); const cl = (j.opt && j.opt.cls) || ''; if (cl !== CLS) { CLS = cl; V = cl ? new Function('x', 'Y', 'return ' + cl).bind(null) : (x => Y.search(x) < 6); if (cl) { const f = V; V = x => f(x, Y); } cache = new Map(); } parentPort.postMessage(cost(j.feats, j.Z, j.lr, j.opt || {})); });
