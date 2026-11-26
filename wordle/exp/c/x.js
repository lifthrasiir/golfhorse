// experimental mixer variants on the current feature set
const { col, D, N, T0, B } = require('./m.js');
const SEL = Int32Array.from(D, d => d.s.length * 2 + (d.k ? 0 : 1));
function cost(feats, o = {}) {
  const { w0 = .04, lr = 900, pri = .2, inc = 6, mode = '', a = 1, b2 = 0, eps = 1, sel2 } = o;
  const n = feats.length, cols = feats.map(col);
  const cnt = cols.map(c => new Float64Array(2 * c.n));
  const wts = new Float64Array(400 * n).fill(w0), G = new Float64Array(400 * n), W2 = new Float64Array(400 * n);
  const lg = new Float64Array(n), ix = new Int32Array(n), cnt_s = new Float64Array(400);
  const S2 = sel2 ? Int32Array.from(D, sel2) : null;
  let bits = 0;
  for (let i = 0; i < N; i++) {
    const o = SEL[i] * n, o2 = S2 ? (100 + S2[i]) * n : 0; let t = 0;
    for (let j = 0; j < n; j++) {
      const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k;
      const y = (c[k] + 1) / (c[k + 1] + pri);
      lg[j] = Math.log(y); t += lg[j] * (wts[o + j] + (S2 ? wts[o2 + j] - w0 : 0));
    }
    const p = 1 / (1 + Math.exp(t)), b = B[i];
    bits -= Math.log2(b ? p : 1 - p);
    const err = b - p; let nrm = 0;
    if (mode == 'nlms') { for (let j = 0; j < n; j++) nrm += lg[j] * lg[j]; }
    const ns = ++cnt_s[SEL[i]];
    for (let j = 0; j < n; j++) {
      const g = err * lg[j];
      let step;
      if (mode == 'ada') { G[o + j] += g * g; step = g / lr / Math.sqrt(eps + G[o + j]); }
      else if (mode == 'rms') { G[o + j] = G[o + j] * a + g * g * (1 - a); step = g / lr / Math.sqrt(eps + G[o + j]); }
      else if (mode == 'nlms') step = g / lr / (eps + nrm);
      else if (mode == 'dec') step = g / lr / (1 + ns / a) ** b2;
      else if (mode == 'sign') step = Math.sign(g) / lr;
      else step = g / lr;
      wts[o + j] -= step; if (S2) wts[o2 + j] -= step;
      cnt[j][ix[j] + b] += inc;
    }
  }
  return bits / Math.log2(141);
}
module.exports = { cost, T0 };
if (require.main === module) {
  const J = [{}, { mode: 'ada', lr: 30, eps: 1 }, { mode: 'ada', lr: 100, eps: 1 }, { mode: 'ada', lr: 300, eps: 1 }, { mode: 'ada', lr: 100, eps: 10 }, { mode: 'ada', lr: 30, eps: 100 },
    { mode: 'nlms', lr: 10, eps: 10 }, { mode: 'nlms', lr: 3, eps: 100 }, { mode: 'nlms', lr: 1, eps: 300 }, { mode: 'nlms', lr: 30, eps: 1 },
    { mode: 'dec', a: 3000, b2: .5, lr: 500 }, { mode: 'dec', a: 10000, b2: .5, lr: 600 }, { mode: 'dec', a: 1000, b2: .3, lr: 500 },
    { sel2: 'd=>d.s.length' }, { sel2: 'd=>0' }, { sel2: 'd=>d.s.length', lr: 1500 }, { sel2: 'd=>Math.min(d.k,3)', lr: 1500 }, { sel2: 'd=>"uoaieysbdrnltcfmphxwgkzjvq".indexOf(d.c)', lr: 1500 }];
  const i = +process.argv[2];
  if (process.argv[2] === undefined) { const cp = require('child_process'); let run = 0, next = 0; const go = () => { if (next >= J.length) return; const k = next++; cp.execFile('node', [__filename, k], (e, so) => { process.stdout.write(so); go(); }); }; for (let w = 0; w < 9; w++) go(); }
  else { const o = { ...J[i] }; if (o.sel2) o.sel2 = eval(o.sel2); console.log(JSON.stringify(J[i]), cost(T0, o).toFixed(1)); }
}
