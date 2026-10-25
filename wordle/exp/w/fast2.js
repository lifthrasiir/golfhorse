// Fast exact replica of the v11-style decoder model. Features are ints v in [0,243): base-3 digits f p0 p1 p2 p3.
const fs = require('fs');
const W = fs.readFileSync(__dirname+'/../../wordle.txt', 'utf8').trim().split('\n');
const Y = process.env.Y || 'eaoiuysbrltndcpmhgkfwjvzxq';
const pre = [1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n))));
const D = []; // {s,c,k,q,b}
(function rec(s) { let k = 0, q; for (const c of Y) { const b = pre[s.length].has(s + c) ? 1 : 0; D.push({ s, c, k, q, b }); if (b) { if (s.length < 4) rec(s + c); k++; q = c; } } })('');
const N = D.length;
const B = Int8Array.from(D, d => d.b);
const SEL = Int32Array.from(D, d => d.s.length * 2 + (d.k ? 0 : 1));
const colCache = new Map();
function col(v) {
  if (colCache.has(v)) return colCache.get(v);
  const dg = v.toString(3).padStart(5, '0');
  const m = new Map(), out = new Int32Array(N);
  for (let i = 0; i < N; i++) {
    const { s, c, k, q } = D[i];
    const key = [...s].map((x, j) => [, Y.search(x) < 6, x][dg[j + 1]]) + c + [, q, k][dg[0]];
    let id = m.get(key); if (id === undefined) m.set(key, id = m.size); out[i] = id;
  }
  out.n = m.size; colCache.set(v, out); return out;
}
function cost(feats, { w0 = .04, lr = 800, pri = .2, inc = 6, inc1 = inc, dec = 0 } = {}) {
  const n = feats.length, cols = feats.map(col);
  const cnt = cols.map(c => new Float64Array(2 * c.n));
  const wts = new Float64Array(10 * n).fill(w0);
  const lg = new Float64Array(n), ix = new Int32Array(n);
  let bits = 0;
  for (let i = 0; i < N; i++) {
    const o = SEL[i] * n; let t = 1;
    for (let j = 0; j < n; j++) {
      const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k;
      const y = dec ? (Math.floor(c[k]) + 1) / (Math.floor(c[k + 1]) + pri) : (c[k] + 1) / (c[k + 1] + pri);
      lg[j] = Math.log(y); t *= y ** wts[o + j];
    }
    const p = 1 / (1 + t), b = B[i];
    bits -= Math.log2(b ? p : 1 - p);
    for (let j = 0; j < n; j++) { wts[o + j] -= (b - p) * lg[j] / lr; if (dec) { cnt[j][ix[j] + 1 - b] *= dec; cnt[j][ix[j] + b] = Math.floor(cnt[j][ix[j] + b]); } cnt[j][ix[j] + b] += b ? inc1 : inc; }
  }
  return bits;
}
module.exports = { cost, col, D, N };
if (require.main === module) {
  const t = fs.readFileSync(process.argv[2], 'utf8');
  const fe = [...t.match(/T=\[\.\.\."([^"]*)"\]/)[1]].map(c => c.charCodeAt());
  console.time('c'); const b = cost(fe); console.timeEnd('c');
  console.log(N, b, b / Math.log2(141));
}
