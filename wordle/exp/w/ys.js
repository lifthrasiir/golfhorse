// local search on sibling order Y (vowel class = first 6). node ys.js feats-json Y0
const fs = require('fs');
const W = fs.readFileSync(__dirname+'/../../wordle.txt', 'utf8').trim().split('\n');
const pre = [1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n))));
const feats = JSON.parse(process.argv[2]);
function cost(Y, { w0 = .04, lr = 800, pri = .2, inc = 6 } = {}) {
  const D = [];
  (function rec(s) { let k = 0, q; for (const c of Y) { const b = pre[s.length].has(s + c) ? 1 : 0; D.push({ s, c, k, q, b }); if (b) { if (s.length < 4) rec(s + c); k++; q = c; } } })('');
  const N = D.length, n = feats.length;
  const cols = feats.map(v => {
    const dg = v.toString(3).padStart(5, '0'); const m = new Map(), out = new Int32Array(N);
    for (let i = 0; i < N; i++) { const { s, c, k, q } = D[i];
      const key = [...s].map((x, j) => [, Y.search(x) < 6, x][dg[j + 1]]) + c + [, q, k][dg[0]];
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
if (require.main === module) {
  let Y = process.argv[3], best = cost(Y); console.log('start', Y, best.toFixed(2));
  let improved = true;
  while (improved) {
    improved = false;
    for (let a = 0; a < 26; a++) for (let b = a + 1; b < 26; b++) {
      if ((a < 6) != (b < 6)) continue;
      const y = [...Y];[y[a], y[b]] = [y[b], y[a]]; const Yn = y.join('');
      const c = cost(Yn); if (c < best - 0.01) { best = c; Y = Yn; improved = true; console.log(Y, best.toFixed(2)); }
    }
    // also moves: take letter and insert elsewhere (same class)
    for (let a = 6; a < 26; a++) for (let b = 6; b < 26; b++) {
      if (a == b) continue; const y = [...Y]; const [ch] = y.splice(a, 1); y.splice(b, 0, ch); const Yn = y.join('');
      const c = cost(Yn); if (c < best - 0.01) { best = c; Y = Yn; improved = true; console.log('mv', Y, best.toFixed(2)); }
    }
  }
  console.log('final', Y, best.toFixed(2));
}
