// parallel steepest-descent on sibling order Y (swaps within class, moves among consonants), noc-aware.
// node ys3.js feats.json Y0 [optsjson]
const { Worker, isMainThread, parentPort, workerData } = require('worker_threads');
const fs = require('fs');
const W = fs.readFileSync(__dirname + '/../../wordle.txt', 'utf8').trim().split('\n');
function cost(Y, feats, { w0 = .04, lr = 800, pri = .2, inc = 6 } = {}) {
  const pre = cost.pre || (cost.pre = [1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n)))));
  const D = [];
  (function rec(s) { let k = 0, q; for (const c of Y) { const b = pre[s.length].has(s + c) ? 1 : 0; D.push({ s, c, k, q, b }); if (b) { if (s.length < 4) rec(s + c); k++; q = c; } } })('');
  const N = D.length, n = feats.length;
  const cols = feats.map(([v, a]) => {
    const dg = v.toString(3).padStart(5, '0'); const m = new Map(), out = new Int32Array(N);
    for (let i = 0; i < N; i++) { const { s, c, k, q } = D[i];
      const key = [...s].map((x, j) => [, Y.search(x) < 6, x][dg[j + 1]]) + (a == 'noc' ? '' : c) + [, q, k][dg[0]];
      let id = m.get(key); if (id === undefined) m.set(key, id = m.size); out[i] = id; }
    out.n = m.size; return out; });
  const cnt = cols.map(c => new Float64Array(2 * c.n)), wts = new Float64Array(10 * n).fill(w0), lg = new Float64Array(n), ix = new Int32Array(n);
  let bits = 0;
  for (let i = 0; i < N; i++) {
    const d = D[i], o = (d.s.length * 2 + (d.k ? 0 : 1)) * n; let t = 1;
    for (let j = 0; j < n; j++) { const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k; const y = (c[k] + 1) / (c[k + 1] + pri); lg[j] = Math.log(y); t *= y ** wts[o + j]; }
    const p = 1 / (1 + t), b = d.b; bits -= Math.log2(b ? p : 1 - p);
    for (let j = 0; j < n; j++) { wts[o + j] -= (b - p) * lg[j] / lr; cnt[j][ix[j] + b] += inc; }
  }
  return bits / Math.log2(141);
}
module.exports = { cost };
if (!isMainThread) { parentPort.on('message', j => parentPort.postMessage(cost(j.Y, workerData.feats, workerData.opts))); }
else if (require.main === module) {
  const feats = JSON.parse(fs.readFileSync(process.argv[2])); const opts = JSON.parse(process.argv[4] || '{}');
  const ws = [...Array(+(process.env.NW || 9))].map(() => new Worker(__filename, { workerData: { feats, opts } }));
  const run = jobs => new Promise(res => { const out = []; let q = 0, done = 0; ws.forEach(w => { const nx = () => { if (q < jobs.length) { const j = q++; w.once('message', r => { out[j] = r; if (++done == jobs.length) res(out); else nx(); }); w.postMessage(jobs[j]); } }; nx(); }); });
  (async () => {
    let Y = process.argv[3]; let [best] = await run([{ Y }]); console.log('start', Y, best.toFixed(2));
    for (;;) {
      const C = new Set();
      for (let a = 0; a < 26; a++) for (let b = a + 1; b < 26; b++) if ((a < 6) == (b < 6)) { const y = [...Y];[y[a], y[b]] = [y[b], y[a]]; C.add(y.join('')); }
      for (let a = 6; a < 26; a++) for (let b = 6; b < 26; b++) if (Math.abs(a - b) > 1) { const y = [...Y]; const [ch] = y.splice(a, 1); y.splice(b, 0, ch); C.add(y.join('')); }
      const L = [...C]; const r = await run(L.map(Y => ({ Y })));
      const o = r.map((x, i) => [x, L[i]]).sort((a, b) => a[0] - b[0]);
      console.log('best', o[0][1], o[0][0].toFixed(2), '| next', o.slice(1, 4).map(x => x[0].toFixed(2)).join(' '));
      if (o[0][0] > best - 0.05) break; best = o[0][0]; Y = o[0][1];
    }
    console.log('final', Y, best.toFixed(2)); ws.forEach(w => w.terminate());
  })();
}
