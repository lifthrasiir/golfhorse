// Quantized per-feature count parameters: y = (m0*I(z) + A(z)) / (m1 + B(z)), one char z per feature.
// node q.js design feats.json out.json [startZ.json]     (worker threads; exhaustive or local search per feature)
const { Worker, isMainThread, parentPort } = require('worker_threads');
const fs = require('fs');
const DES = {
  // name: [I, A, B, zmax, moves]
  q5: [z => 2 ** (2 - z % 5), z => 16 ** (1 - z / 5 % 5), z => 16 ** (2 - z / 25), 128],
  q5b: [z => 4 ** (1 - z % 5), z => 16 ** (1 - z / 5 % 5), z => 16 ** (2 - z / 25), 128],
  q5c: [z => 3 ** -(z % 5), z => 9 ** (2 - z / 5 % 5), z => 9 ** (3 - z / 25), 128],
  q4: [z => 4 ** -(z % 4), z => 9 ** (2 - z / 4 % 6), z => 9 ** (3 - z / 24), 128],
  w11: [z => 2 ** -(z % 8), z => 3 ** (4 - z / 8 % 16), z => 3 ** (5 - z / 128), 2048],
  ib: [z => 2 ** (2 - z % 11), z => .2, z => 3 ** (5 - z / 11), 128],
  ib4: [z => 2 ** (2 - z % 11), z => 1 / 6, z => 4 ** (4 - z / 11), 128],
  ab: [z => 1, z => 3 ** (4 - z % 11), z => 3 ** (5 - z / 11), 128],
  ai: [z => 2 ** -(z % 8), z => 3 ** (4 - z / 8), z => 1 / 30, 128],
};
const BAD = z => [34, 92, 10, 13].includes(z);
const zb = z => z < 128 ? 1 : z < 2048 ? 2 : 3;
if (!isMainThread) {
  const { col, D, N } = require('./m2.js'); const { B } = require('./m.js');
  const SEL = Int32Array.from(D, d => d.s.length * 2 + (d.k ? 0 : 1));
  const cost = (feats, Z, des, { lr = 800, w0 = .04 } = {}) => {
    const [fI, fA, fB] = DES[des];
    const n = feats.length, cols = feats.map(col);
    const cnt = cols.map(c => new Float64Array(2 * c.n));
    const I = Z.map(fI), A = Z.map(fA), Bp = Z.map(fB);
    const wts = new Float64Array(10 * n).fill(w0), lg = new Float64Array(n), ix = new Int32Array(n);
    let bits = 0;
    for (let i = 0; i < N; i++) {
      const o = SEL[i] * n; let t = 1;
      for (let j = 0; j < n; j++) {
        const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k;
        const y = (c[k] * I[j] + A[j]) / (c[k + 1] + Bp[j]);
        lg[j] = Math.log(y); t *= y ** wts[o + j];
      }
      const p = 1 / (1 + t), b = B[i];
      bits -= Math.log2(b ? p : 1 - p);
      for (let j = 0; j < n; j++) { wts[o + j] -= (b - p) * lg[j] / lr; cnt[j][ix[j] + b]++; }
    }
    return bits / Math.log2(144);
  };
  parentPort.on('message', j => parentPort.postMessage(cost(j.feats, j.Z, j.des, j.opts)));
} else {
  const mk = (NW = 9) => {
    const ws = [...Array(NW)].map(() => new Worker(__filename));
    const run = jobs => new Promise(res => { const out = []; let q = 0, done = 0; if (!jobs.length) return res(out);
      ws.forEach(w => { const nx = () => { if (q < jobs.length) { const j = q++; w.once('message', r => { out[j] = r; if (++done == jobs.length) res(out); else nx(); }); w.postMessage(jobs[j]); } }; nx(); }); });
    return { run, close: () => ws.forEach(w => w.terminate()) };
  };
  module.exports = { DES, mk, zb, BAD };
  if (require.main === module) (async () => {
    const [des, ff, outf, zf] = process.argv.slice(2);
    const feats = ff == '-' ? require('./m2.js').T0 : JSON.parse(fs.readFileSync(ff));
    const [fI, fA, fB, zmax] = DES[des]; const n = feats.length;
    const { run, close } = mk();
    // start: closest to the old constants (I=1, A=1/6, B=1/30)
    const dist = z => Math.abs(Math.log(fI(z))) + Math.abs(Math.log(fA(z) * 6)) + Math.abs(Math.log(fB(z) * 30));
    let z0 = 0; for (let z = 0; z < zmax; z++) if (!BAD(z) && dist(z) < dist(z0)) z0 = z;
    let Z = zf ? JSON.parse(fs.readFileSync(zf)) : Array(n).fill(z0);
    const tot = (c, Z) => c + Z.reduce((a, z) => a + zb(z), 0);
    let best = tot((await run([{ feats, Z, des }]))[0], Z); console.log('start z0', z0, best.toFixed(2));
    for (let pass = 0; pass < 6; pass++) {
      const b0 = best;
      for (let j = 0; j < n; j++) {
        let cand = [];
        if (zmax <= 128) for (let z = 0; z < zmax; z++) cand.push(z);
        else { const s = new Set(); for (const m of [1, 8, 128]) for (const k of [-3, -2, -1, 1, 2, 3]) s.add(Z[j] + m * k); for (let k = 0; k < 40; k++) s.add(Math.random() * zmax | 0); cand = [...s]; }
        cand = cand.filter(z => z >= 0 && z < zmax && !BAD(z) && z != Z[j]);
        const r = await run(cand.map(z => ({ feats, Z: Z.map((x, i) => i == j ? z : x), des })));
        let bi = -1, bv = best; r.forEach((c, i) => { const v = tot(c, Z.map((x, k) => k == j ? cand[i] : x)); if (v < bv - 0.005) { bv = v; bi = i; } });
        if (bi >= 0) { Z[j] = cand[bi]; best = bv; }
      }
      console.log('pass', pass, best.toFixed(2), JSON.stringify(Z)); fs.writeFileSync(outf, JSON.stringify(Z));
      if (best > b0 - 0.3) break;
    }
    close();
  })();
}
