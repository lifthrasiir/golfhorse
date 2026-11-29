// static-oracle mixer: dump the inputs of the adaptive replica, then fit per-set logistic weights by Newton; compare costs
const fs = require('fs'); const st = JSON.parse(fs.readFileSync(process.argv[2]));
const W = fs.readFileSync(__dirname + '/../../wordle.txt', 'utf8').trim().split('\n');
const pre = [1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n)))); const Y = st.Y;
const D = []; (function rec(s) { let k = 0, q; for (const c of Y) { const b = pre[s.length].has(s + c) ? 1 : 0; D.push({ s, c, k, q, b }); if (b) { if (s.length < 4) rec(s + c); k++; q = c; } } })('');
const N = D.length, V = x => Y.search(x) < 6, n = st.feats.length;
const cols = st.feats.map(sp => { const m = new Map(), o = new Int32Array(N); for (let i = 0; i < N; i++) { const d = D[i], el = [d.c, d.q, d.k, ...d.s]; let key = ''; for (let j = 0; j < el.length; j++) { const x = el[j], g = sp[j]; key += (g == 0 ? x : g == 1 ? V(x) : '') + ','; } let id = m.get(key); if (id === undefined) m.set(key, id = m.size); o[i] = id; } o.n = m.size; return o; });
const I = st.Z.map(z => 2 ** (2 - z % 11)), A1 = st.Z.map(z => 3 ** (5 - z / 11)), LR = st.lr;
const X = new Float64Array(N * n), S = new Int8Array(N), B = new Int8Array(N); const cnt = cols.map(c => new Float64Array(2 * c.n));
const wts = new Float64Array(10 * n).fill(.04); let ad = 0;
for (let i = 0; i < N; i++) { const d = D[i], o = d.s.length * 2 + !d.k; S[i] = o; B[i] = d.b; let t = 1;
  for (let j = 0; j < n; j++) { const k = cols[j][i] * 2, c = cnt[j]; const y = (c[k] * I[j] + .2) / (c[k + 1] + A1[j]); X[i * n + j] = -Math.log(y); t *= y ** wts[o * n + j]; }
  const p = 1 / (1 + t); ad -= Math.log2(d.b ? p : 1 - p);
  for (let j = 0; j < n; j++) { wts[o * n + j] += (d.b - p) * X[i * n + j] / LR; cnt[j][cols[j][i] * 2 + d.b]++; } }
console.log('adaptive', (ad / Math.log2(144)).toFixed(1));
// Newton per set (with bias)
let tot = 0; const m = n + 1;
for (let o = 0; o < 10; o++) { const idx = []; for (let i = 0; i < N; i++) if (S[i] == o) idx.push(i); if (!idx.length) continue;
  let w = new Float64Array(m); for (let j = 0; j < n; j++) w[j] = .04;
  let L = 0;
  for (let it = 0; it < 30; it++) { const g = new Float64Array(m), H = new Float64Array(m * m); L = 0;
    for (const i of idx) { let z = w[n]; for (let j = 0; j < n; j++) z += w[j] * X[i * n + j]; const p = 1 / (1 + Math.exp(-z)); L -= Math.log2(B[i] ? p : 1 - p);
      const e = p - B[i], h = p * (1 - p) + 1e-12; for (let a = 0; a < m; a++) { const xa = a < n ? X[i * n + a] : 1; g[a] += e * xa; for (let b2 = a; b2 < m; b2++) H[a * m + b2] += h * xa * (b2 < n ? X[i * n + b2] : 1); } }
    for (let a = 0; a < m; a++) { H[a * m + a] += 1e-6; for (let b2 = 0; b2 < a; b2++) H[a * m + b2] = H[b2 * m + a]; }
    // solve H d = g
    const A = H.slice(), r = g.slice(); for (let c = 0; c < m; c++) { let pv = c; for (let r2 = c + 1; r2 < m; r2++) if (Math.abs(A[r2 * m + c]) > Math.abs(A[pv * m + c])) pv = r2;
      for (let k = 0; k < m; k++) { const tmp = A[c * m + k]; A[c * m + k] = A[pv * m + k]; A[pv * m + k] = tmp; } { const tmp = r[c]; r[c] = r[pv]; r[pv] = tmp; }
      for (let r2 = c + 1; r2 < m; r2++) { const f = A[r2 * m + c] / A[c * m + c]; for (let k = c; k < m; k++) A[r2 * m + k] -= f * A[c * m + k]; r[r2] -= f * r[c]; } }
    const dd = new Float64Array(m); for (let c = m - 1; c >= 0; c--) { let s = r[c]; for (let k = c + 1; k < m; k++) s -= A[c * m + k] * dd[k]; dd[c] = s / A[c * m + c]; }
    let mx = 0; for (let a = 0; a < m; a++) { w[a] -= dd[a]; mx = Math.max(mx, Math.abs(dd[a])); } if (mx < 1e-7) break; }
  console.log('set', o, idx.length, (L / Math.log2(144)).toFixed(1)); tot += L; }
console.log('static oracle', (tot / Math.log2(144)).toFixed(1));
