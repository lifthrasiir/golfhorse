// CM evaluator v2: multiple summed weight sets, APM stage. usage: node cm2.js <config.js>
const { D } = require('./h1.js');
const cfg = require(require('path').resolve(process.argv[2]));
const E = process.env;
const ctxs = cfg.ctxs, N = ctxs.length;
const TB = +process.env.TB || 22, TM = (1 << TB) - 1;
const P = ctxs.map(() => new Float64Array(1 << TB).fill(0.5));
const C = ctxs.map(() => new Uint16Array(1 << TB));
const LIM = +E.LIM || cfg.lim || 60;
const CI = +E.CI || 1.5, CF = +E.CF || 0;
function h(s) { let x = 2166136261; for (let i = 0; i < s.length; i++) x = Math.imul(x ^ s.charCodeAt(i), 16777619); return (x ^ x >>> 15) & TM; }
const sels = cfg.sels || [d => d.t];
const Wm = sels.map(() => new Map());
const w0 = (cfg.w0 || 0.3) / (E.MIX2 ? 1 : sels.length);
const lr = +E.LR || cfg.lr || 0.003;
const st = p => Math.log(p / (1 - p)), sq = x => 1 / (1 + Math.exp(-x));
const apms = cfg.apms || [], AR = +E.AR || cfg.ar || 0.02, AW = E.AW ? +E.AW : cfg.aw ?? 0.5;
const A = apms.map(() => new Map());
const COST = new Float32Array(D.length); let di = 0;
let bits = 0; const bt = [0, 0, 0];
const idx = new Int32Array(N), inp = new Float64Array(N + 1);
const W2 = new Map(), L2 = +E.L2 || 0.002;
const key2 = cfg.key2 || (d => d.t);
const getW2 = k => { let w = W2.get(k); if (!w) W2.set(k, w = new Float64Array(sels.length).fill(1 / sels.length)); return w; };
const getW = (m, k) => { let w = m.get(k); if (!w) m.set(k, w = new Float64Array(N + 1).fill(w0)); return w; };
for (const d of D) {
  for (let i = 0; i < N; i++) {
    const j = idx[i] = h(ctxs[i](d) + '|' + i);
    const p = P[i][j];
    inp[i] = st(Math.min(Math.max(p, 1e-4), 1 - 1e-4));
    if (CF) inp[i] *= C[i][j] / (C[i][j] + CF);
  }
  inp[N] = 0.3;
  const ws = sels.map((f, k) => getW(Wm[k], f(d)));
  let t = 0; const tk = [];
  for (const w of ws) { let u = 0; for (let i = 0; i <= N; i++) u += w[i] * inp[i]; tk.push(u); t += u; }
  let w2;
  if (E.MIX2) { w2 = getW2(key2(d)); t = 0; for (let k = 0; k < tk.length; k++) t += w2[k] * tk[k]; }
  let pm = sq(t);
  // APM
  let p = pm;
  const ast = [];
  if (apms.length) {
    const x = Math.min(Math.max(t, -7.999), 7.999) * 2 + 16, lo = Math.floor(x), fr = x - lo;
    let s = 0;
    apms.forEach((f, k) => {
      const key = f(d); let a = A[k].get(key);
      if (!a) { a = new Float64Array(33); for (let i = 0; i < 33; i++) a[i] = sq((i - 16) / 2); A[k].set(key, a); }
      s += a[lo] * (1 - fr) + a[lo + 1] * fr; ast.push([a, lo, fr]);
    });
    p = s / apms.length * (1 - AW) + pm * AW;
  }
  p = Math.min(Math.max(p, 1 / 8192), 1 - 1 / 8192);
  const b = d.b, c = -Math.log2(b ? p : 1 - p);
  bits += c; bt[d.t] += c; COST[di++] = c;
  const err = b - pm;
  if (E.MIX2) {
    ws.forEach((w, k) => { const e1 = b - sq(tk[k]); for (let i = 0; i <= N; i++) w[i] += lr * e1 * inp[i]; });
    for (let k = 0; k < tk.length; k++) w2[k] += L2 * err * tk[k];
  } else for (const w of ws) for (let i = 0; i <= N; i++) w[i] += lr * err * inp[i];
  for (const [a, lo, fr] of ast) { a[lo] += (b - a[lo]) * AR * (1 - fr); a[lo + 1] += (b - a[lo + 1]) * AR * fr; }
  for (let i = 0; i < N; i++) {
    const j = idx[i], n = C[i][j];
    P[i][j] += (b - P[i][j]) / (n + CI);
    if (n < LIM) C[i][j] = n + 1;
  }
}
console.log('bytes@7', (bits / 7) | 0, 'E,M,L', bt.map(x => (x / 7) | 0).join(','));
if (E.DUMP) require('fs').writeFileSync(E.DUMP, Buffer.from(COST.buffer));
