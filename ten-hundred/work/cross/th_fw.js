const fs = require('fs');
// Trace ten-hundred stretches for every decision & measure continuous optimal weights under:
// (a) Full 45 sets [D/0, j, v<$, !v[j]] (current semi-static: 52 B code + 18.9 B side)
// (b) 16 sets [D<0, j, v<$] (no !v[j], E/L merged -> 16-digit table, ~26 B code + 0 B side)
// (c) 8 sets [j, v<$] (single 8-digit table for all D -> ~16 B code + 0 B side)
const W = fs.readFileSync('ten-hundred/ten-hundred.txt', 'utf8').trim().split('\n');
const SET = new Set(W), PRE = new Set();
for (const w of W) for (let i = 0; i <= w.length; i++) PRE.add(w.slice(0, i));
const ORD = '_oeiauyrlhntspgwcmdkfbvzxqj';

// Collect rows: {b, xs[8], keys_a[8], keys_b[8], keys_c[8]}
const F = {};
const rows = [];
function dec(s, A, D, b) {
  const xs = [], ka = [], kb = [], kc = [];
  const js = [3, 1, 2, 5];
  let idx = 0;
  for (const j of js) {
    for (const isA of [0, 1]) {
      const v = isA ? A : s;
      const ck = D + v.slice(-j) + j;
      const c = F[ck] || (F[ck] = [3, 1]);
      xs.push(Math.log(c[0] / c[1]));
      const lt = (v < s) ? 1 : 0;
      const short = !v[j] ? 1 : 0;
      const dt = D === 0 ? 'E' : (D < 0 ? 'M' : 'L');
      ka.push(`${dt}_${j}_${lt}_${short}`);
      kb.push(`${D < 0 ? 'M' : 'EL'}_${j}_${lt}`);
      kc.push(`${j}_${lt}`);
      c[b] += 6;
      idx++;
    }
  }
  rows.push({ b, xs, ka, kb, kc });
}

function dfs(s, A) {
  for (let l = 0; l < ORD.length; l++) {
    const bL = l === 0 ? SET.has(s) : PRE.has(s + ORD[l]);
    dec(s, A, l, bL ? 1 : 0);
    if (bL) {
      if (l > 0) dfs(s + ORD[l], A + +(l < 7));
      let more = 0;
      for (let c = l + 1; c < ORD.length; c++) if (PRE.has(s + ORD[c])) { more = 1; break; }
      dec(s, A, ~l >> 3, more);
      if (!more) break;
    }
  }
}
dfs('', [2]);

// Fit continuous optimal weights via Newton/GD for a key grouping
function fitGrouping(name, keyField) {
  const keyMap = new Map();
  for (const r of rows) for (const k of r[keyField]) if (!keyMap.has(k)) keyMap.set(k, keyMap.size);
  const K = keyMap.size;
  const w = new Float64Array(K).fill(0.2);
  const rKeys = rows.map(r => r[keyField].map(k => keyMap.get(k)));
  for (let it = 0; it < 200; it++) {
    const g = new Float64Array(K), h = new Float64Array(K);
    for (let i = 0; i < rows.length; i++) {
      const r = rows[i], ks = rKeys[i];
      let z = 0;
      for (let j = 0; j < 8; j++) z += w[ks[j]] * r.xs[j];
      const p = 1 / (1 + Math.exp(Math.max(-30, Math.min(30, z)))); // P(b=1) = 1/(1+t) = 1/(1+exp(z))
      const e = r.b - p; // d(-log p)/dw = (b - p) * x  (since log(1+exp(z)) - b*(-z) -> wait: -log P(b) = log(1+exp(z)) + b*z? No! P(1)=1/(1+e^z), -log P(1)=log(1+e^z), deriv = e^z/(1+e^z) = 1-p; P(0)=e^z/(1+e^z), -log P(0)=log(1+e^z)-z, deriv = -p. So deriv = b - p!)
      const pq = p * (1 - p);
      for (let j = 0; j < 8; j++) {
        g[ks[j]] += e * r.xs[j];
        h[ks[j]] += pq * r.xs[j] * r.xs[j];
      }
    }
    for (let k = 0; k < K; k++) w[k] -= 0.5 * g[k] / (h[k] + 5);
  }
  let bits = 0;
  for (let i = 0; i < rows.length; i++) {
    const r = rows[i], ks = rKeys[i];
    let z = 0;
    for (let j = 0; j < 8; j++) z += w[ks[j]] * r.xs[j];
    const p = 1 / (1 + Math.exp(Math.max(-30, Math.min(30, z))));
    bits -= Math.log2(r.b ? p : 1 - p);
  }
  console.log(`${name.padEnd(28)}: K=${String(K).padStart(2)} sets, ideal142=${(bits/Math.log2(142)).toFixed(2)} B`);
}

fitGrouping('Full [D/0,j,v<$,!v[j]]', 'ka');
fitGrouping('Fixed 16 [D<0,j,v<$]', 'kb');
fitGrouping('Fixed 8  [j,v<$]', 'kc');
