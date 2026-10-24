// Generic CM evaluator over decision list. usage: node cm.js <config.js>
const { D } = require('./h1.js');
const cfg = require(require('path').resolve(process.argv[2]));
const ctxs = cfg.ctxs; // array of d => string
const N = ctxs.length;
const TB = 22, TM = (1 << TB) - 1;
const P = ctxs.map(() => new Float64Array(1 << TB).fill(0.5));
const C = ctxs.map(() => new Uint16Array(1 << TB));
const LIM = +process.env.LIM || cfg.lim || 255;
function h(s) { let x = 2166136261; for (let i = 0; i < s.length; i++) x = Math.imul(x ^ s.charCodeAt(i), 16777619); return (x ^ x >>> 15) & TM; }
const sel = cfg.sel || (d => d.t);
const NS = cfg.nsel || 64;
const Wt = new Float64Array(NS * (N + 1)).fill(cfg.w0 || 0.3);
const lr = +process.env.LR || cfg.lr || 0.002;
const st = p => Math.log(p / (1 - p));
let bits = 0; const bt = [0, 0, 0];
const idx = new Int32Array(N), inp = new Float64Array(N + 1);
for (const d of D) {
  let t = 0; const s = sel(d) * (N + 1);
  for (let i = 0; i < N; i++) {
    const j = idx[i] = h(ctxs[i](d) + '|' + i);
    const n = C[i][j], p = P[i][j];
    // confidence-ish input
    inp[i] = st(Math.min(Math.max(p, 1e-4), 1 - 1e-4));
    t += Wt[s + i] * inp[i];
  }
  inp[N] = 0.3; t += Wt[s + N] * inp[N];
  let p = 1 / (1 + Math.exp(-t));
  p = Math.min(Math.max(p, 1 / 4096), 1 - 1 / 4096);
  const b = d.b, c = -Math.log2(b ? p : 1 - p);
  bits += c; bt[d.t] += c;
  const err = b - p;
  for (let i = 0; i <= N; i++) Wt[s + i] += lr * err * inp[i];
  for (let i = 0; i < N; i++) {
    const j = idx[i], n = C[i][j];
    P[i][j] += (b - P[i][j]) / (n + 1.5);
    if (n < LIM) C[i][j] = n + 1;
  }
}
console.log('bytes@7', (bits / 7) | 0, 'E,M,L', bt.map(x => (x / 7) | 0).join(','));
