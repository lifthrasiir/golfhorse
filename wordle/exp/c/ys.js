// Sibling-order steepest descent for a jo.js state (design ib). node ys.js state.json
// env FREE=1: class fixed to aeiouy and decoupled from the order (any swap/move); default keeps the first six as the class.
const { Worker, isMainThread, parentPort, workerData } = require('worker_threads');
const fs = require('fs');
const W = fs.readFileSync(__dirname + '/../../wordle.txt', 'utf8').trim().split('\n');
const pre = [1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n))));
const FREE = !!process.env.FREE;
function cost(Y, { feats, Z, A = .2, lr = 800 }) {
  const V = FREE ? x => 'aeiouy'.includes(x) : x => Y.indexOf(x) < 6;
  const D = [];
  (function rec(s, pq) { let k = 0, q; for (const c of Y) { const b = pre[s.length].has(s + c) ? 1 : 0; D.push({ s, c, k, q, pq, b }); if (b) { if (s.length < 4) rec(s + c, q); k++; q = c; } } })('');
  const N = D.length, n = feats.length;
  const cols = feats.map(sp => {
    const [cm, fl, ps] = sp.split('/'); const m = new Map(), out = new Int32Array(N);
    for (let i = 0; i < N; i++) { const d = D[i], { s, c } = d;
      let key = cm + '|';
      for (let j = 0; j < s.length; j++) { const x = s[j], o = ps[j]; key += (o == 0 ? '' : o == 1 ? V(x) : o == 2 ? x : x == c) + ','; }
      key += cm == 1 ? c : cm == 2 ? V(c) : '';
      if (fl) key += '#' + d[fl];
      let id = m.get(key); if (id === undefined) m.set(key, id = m.size); out[i] = id; }
    out.n = m.size; return out; });
  const I = Z.map(z => 2 ** (2 - z % 11)), Bp = Z.map(z => 3 ** (5 - z / 11));
  const cnt = cols.map(c => new Float64Array(2 * c.n)), wts = new Float64Array(10 * n).fill(.04), lg = new Float64Array(n), ix = new Int32Array(n);
  let bits = 0;
  for (let i = 0; i < N; i++) {
    const d = D[i], o = (d.s.length * 2 + (d.k ? 0 : 1)) * n; let t = 1;
    for (let j = 0; j < n; j++) { const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k; const y = (c[k] * I[j] + A) / (c[k + 1] + Bp[j]); lg[j] = Math.log(y); t *= y ** wts[o + j]; }
    const p = 1 / (1 + t), b = d.b; bits -= Math.log2(b ? p : 1 - p);
    for (let j = 0; j < n; j++) { wts[o + j] -= (b - p) * lg[j] / lr; cnt[j][ix[j] + b]++; }
  }
  return bits / Math.log2(144);
}
if (!isMainThread) parentPort.on('message', Y => parentPort.postMessage(cost(Y, workerData)));
else {
  const sf = process.argv[2]; const st = JSON.parse(fs.readFileSync(sf));
  const ws = [...Array(+(process.env.NW || 9))].map(() => new Worker(__filename, { workerData: st }));
  const run = jobs => new Promise(res => { const out = []; let q = 0, done = 0; ws.forEach(w => { const nx = () => { if (q < jobs.length) { const j = q++; w.once('message', r => { out[j] = r; if (++done == jobs.length) res(out); else nx(); }); w.postMessage(jobs[j]); } }; nx(); }); });
  (async () => {
    let Y = st.Y || 'uoaieysbdrnltcfmphxwgkzjvq'; let [best] = await run([Y]); console.log('start', Y, best.toFixed(2));
    for (;;) {
      const C = new Set();
      for (let a = 0; a < 26; a++) for (let b = a + 1; b < 26; b++) if (FREE || (a < 6) == (b < 6)) { const y = [...Y];[y[a], y[b]] = [y[b], y[a]]; C.add(y.join('')); }
      for (let a = FREE ? 0 : 6; a < 26; a++) for (let b = FREE ? 0 : 6; b < 26; b++) if (Math.abs(a - b) > 1) { const y = [...Y]; const [ch] = y.splice(a, 1); y.splice(b, 0, ch); C.add(y.join('')); }
      const L = [...C]; const r = await run(L);
      const o = r.map((x, i) => [x, L[i]]).sort((a, b) => a[0] - b[0]);
      console.log('best', o[0][1], o[0][0].toFixed(2), '| next', o.slice(1, 4).map(x => x[0].toFixed(2)).join(' '));
      if (o[0][0] > best - 0.05) break; best = o[0][0]; Y = o[0][1];
      if (!process.env.DRY) { const s2 = JSON.parse(fs.readFileSync(sf)); s2.Y = Y; fs.writeFileSync(sf, JSON.stringify(s2)); }
    }
    console.log('final', Y, best.toFixed(2)); ws.forEach(w => w.terminate());
  })();
}
