// Worker: replica of the decoder model with options. message {feats, Z, Y, lr, a0, w0, opt} -> data bytes
// opt.share: contexts with the same code share counts (as the decoder does). opt.inc1: increment for 1-bits.
// opt.upd: 'std' | expression string for the error factor given b,p (e.g. '(b-p)')
// opt.zf: [Iexpr, A1expr] functions of z (strings)
const { parentPort } = require('worker_threads');
const fs = require('fs');
const W = fs.readFileSync(__dirname + '/../../wordle.txt', 'utf8').trim().split('\n');
const pre = [1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n))));
let Y, D, N, Bt, cache = new Map();
const setY = y => { Y = y; D = []; (function rec(s) { let k = 0, q; for (const c of Y) { const b = pre[s.length].has(s + c) ? 1 : 0; D.push({ s, c, k, q, b }); if (b) { if (s.length < 4) rec(s + c); k++; q = c; } } })(''); D.forEach((d, i) => d.pb = i ? D[i - 1].b : 0); N = D.length; Bt = Int8Array.from(D, d => d.b); cache = new Map(); };
const CLS = +(process.env.CLS || 6), V = x => Y.search(x) < CLS;
const col = sp => { let o = cache.get(sp); if (o) return o;
  const m = new Map(); o = new Int32Array(N);
  for (let i = 0; i < N; i++) { const d = D[i], el = [d.c, d.q, d.k, ...d.s]; let key = '';
    for (let j = 0; j < el.length; j++) { const x = el[j], g = sp[j]; key += (g == 0 ? x : g == 1 ? V(x) : '') + ','; }
    let id = m.get(key); if (id === undefined) m.set(key, id = m.size); o[i] = id; }
  o.n = m.size; if (cache.size > 400) cache.clear(); cache.set(sp, o); return o; };
const SELS = { std: d => d.s.length * 2 + !d.k };
const cost = (feats, Z, LR = 650, A0 = .2, W0 = .04, opt = {}) => {
  const n = feats.length, cols = feats.map(col);
  const store = new Map(), cnt = feats.map((f, j) => { if (opt.share && store.has(f)) return store.get(f); const a = new Float64Array(2 * cols[j].n); store.set(f, a); return a; });
  const zf = opt.zf ? opt.zf.map(e => new Function('z', 'return ' + e)) : [z => 2 ** (2 - z % 11), z => 3 ** (5 - z / 11)];
  const I = Z.map(zf[0]), A1 = Z.map(zf[1]);
  const EX = opt.ex ? Z.map(new Function('z', 'return ' + opt.ex)) : null;
  const W0E = opt.w0e ? Z.map((z, j) => new Function('z', 'j', 'return ' + opt.w0e)(z, j)) : null, AL = opt.al || 0, inc1 = opt.inc1 || 1, SEL = opt.sel ? new Function('d', 'return ' + opt.sel) : SELS.std;
  const LGE = opt.lge ? new Function('r', 'return ' + opt.lge) : null;
  const UPD = opt.upd ? new Function('b', 'p', 'd', 'return ' + opt.upd) : null;
  const wts = new Map(), lg = new Float64Array(n), ix = new Int32Array(n);
  const A0J = opt.a0e ? Z.map((z, j) => new Function('z', 'j', 'return ' + opt.a0e)(z, j)) : null, LRJ = opt.lre ? Z.map((z, j) => new Function('z', 'j', 'return ' + opt.lre)(z, j)) : null;
  let bits = 0, lastw = null;
  const SEEN = opt.seen || null, HB = opt.hist || 0, HM = (1 << HB) - 1;
  const hst = HB ? cols.map(c => new Uint8Array(c.n)) : null, hcnt = HB ? cols.map(c => new Float64Array(2 * c.n << HB)) : null, hw = HB ? new Map() : null, hix = new Int32Array(n), hlg = new Float64Array(n);
  for (let i = 0; i < N; i++) { const d = D[i]; let sk = SEL(d); if (SEEN) for (const j of SEEN) { const k = cols[j][i] * 2; sk += cnt[j][k] + cnt[j][k + 1] > 0 ? '1' : '0'; } let w = wts.get(sk); if (!w) { wts.set(sk, w = new Float64Array(n).fill(W0)); if (W0E) for (let j = 0; j < n; j++) w[j] = W0E[j]; if (opt.inh && lastw) w.set(lastw); } lastw = w; let t = 1;
    for (let j = 0; j < n; j++) { const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k; let y = opt.tied ? ((c[k] + 1) * I[j]) / (c[k + 1] + A1[j]) : AL ? (c[k] ** AL * I[j] + A0) / (c[k + 1] ** AL + A1[j]) : (c[k] * I[j] + (A0J ? A0J[j] : A0)) / (c[k + 1] + A1[j]); if (EX) y = y ** EX[j]; lg[j] = LGE ? LGE(y) : Math.log(y); t *= y ** w[j]; }
    let hwv; if (HB) { hwv = hw.get(sk); if (!hwv) hw.set(sk, hwv = new Float64Array(n).fill(opt.hw0 || W0));
      for (let j = 0; j < n; j++) { const id = cols[j][i], k = (id << HB | hst[j][id]) * 2, c = hcnt[j]; hix[j] = k; const y = (c[k] * I[j] + A0) / (c[k + 1] + A1[j]); hlg[j] = LGE ? LGE(y) : Math.log(y); t *= y ** hwv[j]; } }
    const p = 1 / (1 + t), b = Bt[i]; bits -= Math.log2(b ? p : 1 - p);
    const er = UPD ? UPD(b, p, d) : b - p;
    for (let j = 0; j < n; j++) { w[j] -= LRJ ? er * lg[j] * LRJ[j] : er * lg[j] / LR; cnt[j][ix[j] + b] += b ? inc1 : 1; }
    if (HB) for (let j = 0; j < n; j++) { hwv[j] -= er * hlg[j] / LR; hcnt[j][hix[j] + b]++; const id = cols[j][i]; hst[j][id] = (hst[j][id] << 1 | b) & HM; } }
  return bits / Math.log2(144);
};
parentPort.on('message', j => { if (j.Y !== Y) setY(j.Y); parentPort.postMessage(cost(j.feats, j.Z, j.lr, j.a0, j.w0, j.opt || {})); });
