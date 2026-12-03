// Hessian-weighted search over all 720 context permutations for overlapping
// fixed-weight digit strings (k+(K<0), k+2*(K<0), k>>(K<0), k^(K<0), k|(K<0)).
// Usage: node exp/fw/search_perm.js
const fs = require('fs');
const xp = require('../or/xp.js');

const base = fs.readFileSync(__dirname + '/../../exp/lp/co2.tmpl.js', 'utf8').replace(/\n$/, '');
const ordStart = "_aioruylehtngdskfbmpczwvxqjé .-♂'2♀";
const baseK = base
  .replace(/"([^"]{30,})"\[/, `"${ordStart}"[`)
  .replace('~l>>4', '~l>>3')
  .replace('.map(j=>', '.map((j,k)=>')
  .replace('[K/0,L>1,j]', '[K/0,L>1,k]');
const D36 = xp.dump(baseK);

const {rows, keys, bits} = D36, N = rows.length;
const k2g12 = keys.map(key => {
  const [tp, , k] = key.split(',');
  return (+k) + (tp === '-Infinity' ? 6 : 0);
});
const rows12 = rows.map(r => {
  const mm = new Map();
  for (let i = 0; i < r.length; i += 2) { const g = k2g12[r[i]]; mm.set(g, (mm.get(g) || 0) + r[i+1]); }
  return [...mm].flat();
});
const sg = Float64Array.from(bits, b => b ? -1 : 1);
const f = x => x > 30 ? x : Math.log1p(Math.exp(x));
const names = ['0', 't=1', '2', '3', '-L', '~L'];

// Fit 12-group continuous weights & diagonal Hessian
const w12 = new Float64Array(12).fill(0.2), am = new Float64Array(12), av = new Float64Array(12);
for (let it = 1; it <= 120; it++) {
  const g = new Float64Array(12);
  for (let n = 0; n < N; n++) {
    const r = rows12[n]; let d = 0;
    for (let i = 0; i < r.length; i += 2) d += w12[r[i]] * r[i+1];
    const err = 1 / (1 + Math.exp(-d)) - bits[n];
    for (let i = 0; i < r.length; i += 2) g[r[i]] += err * r[i+1];
  }
  const b1 = 1 - 0.9 ** it, b2 = 1 - 0.999 ** it;
  for (let k = 0; k < 12; k++) {
    am[k] = 0.9 * am[k] + 0.1 * g[k]; av[k] = 0.999 * av[k] + 0.001 * g[k] * g[k];
    w12[k] -= 0.08 * (am[k] / b1) / (Math.sqrt(av[k] / b2) + 1e-8);
  }
}
const h12 = new Float64Array(12);
for (let n = 0; n < N; n++) {
  const r = rows12[n]; let d = 0;
  for (let i = 0; i < r.length; i += 2) d += w12[r[i]] * r[i+1];
  const p = 1 / (1 + Math.exp(-d)), v = p * (1 - p);
  for (let i = 0; i < r.length; i += 2) h12[r[i]] += v * r[i+1] * r[i+1];
}

function perms(arr) {
  if (arr.length <= 1) return [arr];
  const out = [];
  for (let i = 0; i < arr.length; i++) {
    const rest = [...arr.slice(0, i), ...arr.slice(i + 1)];
    for (const p of perms(rest)) out.push([arr[i], ...p]);
  }
  return out;
}
const allPerms = perms([0, 1, 2, 3, 4, 5]);
const dForms = [
  ['/5-1', d => d / 5 - 1, -1], ['/4-1', d => d / 4 - 1, -1],
  ['/5-.6', d => d / 5 - 0.6, 0], ['/6-.7', d => d / 6 - 0.7, 0], ['/7-.6', d => d / 7 - 0.6, 0],
];

for (const [label, nDig, baseCode, mapFn] of [
  ['k>>(K<0) (6dig)',   6, 367, (k, m) => k >> m],
  ['k+(K<0) (7dig)',    7, 367, (k, m) => k + m],
  ['k+2*(K<0) (8dig)',  8, 370, (k, m) => k + 2 * m],
]) {
  const scored = allPerms.map(perm => {
    const buckets = Array.from({length: nDig}, () => []);
    for (let pos = 0; pos < 6; pos++) {
      buckets[mapFn(pos, 0)].push(perm[pos]);
      buckets[mapFn(pos, 1)].push(perm[pos] + 6);
    }
    let pen = 0;
    for (const b of buckets) {
      if (b.length <= 1) continue;
      let sw = 0, sh = 0;
      for (const g of b) { sw += h12[g] * w12[g]; sh += h12[g]; }
      const mean = sw / sh;
      for (const g of b) pen += h12[g] * (w12[g] - mean) ** 2;
    }
    return {perm, pen};
  }).sort((a, b) => a.pen - b.pen);

  let best = {est: 1e9};
  const seen = new Set();
  let tested = 0;
  for (const {perm} of scored) {
    const g2d = new Int32Array(12);
    for (let pos = 0; pos < 6; pos++) { g2d[perm[pos]] = mapFn(pos, 0); g2d[perm[pos] + 6] = mapFn(pos, 1); }
    const sig = [...g2d].join(',');
    if (seen.has(sig)) continue; seen.add(sig);
    if (++tested > 15) break;
    const prows = rows12.map(r => {
      const mm = new Map();
      for (let i = 0; i < r.length; i += 2) { const d = g2d[r[i]]; mm.set(d, (mm.get(d) || 0) + r[i+1]); }
      return [...mm].flat();
    });
    const idx = [...Array(nDig)].map(_ => []);
    prows.forEach((r, n) => { for (let i = 0; i < r.length; i += 2) idx[r[i]].push(n, r[i+1]); });
    const w = new Float64Array(nDig).fill(0.2), am2 = new Float64Array(nDig), av2 = new Float64Array(nDig);
    for (let it = 1; it <= 90; it++) {
      const g = new Float64Array(nDig);
      for (let n = 0; n < N; n++) {
        const r = prows[n]; let d = 0;
        for (let i = 0; i < r.length; i += 2) d += w[r[i]] * r[i+1];
        const err = 1 / (1 + Math.exp(-d)) - bits[n];
        for (let i = 0; i < r.length; i += 2) g[r[i]] += err * r[i+1];
      }
      const b1 = 1 - 0.9 ** it, b2 = 1 - 0.999 ** it;
      for (let k = 0; k < nDig; k++) {
        am2[k] = 0.9 * am2[k] + 0.1 * g[k]; av2[k] = 0.999 * av2[k] + 0.001 * g[k] * g[k];
        w[k] -= 0.08 * (am2[k] / b1) / (Math.sqrt(av2[k] / b2) + 1e-8);
      }
    }
    for (const [fName, fn, dCode] of dForms) {
      const LV = [...Array(10)].map((_, d) => fn(d));
      const q = new Int32Array(nDig), dot = new Float64Array(N), cn = new Float64Array(N);
      for (let k = 0; k < nDig; k++) { let b0 = 0; for (let i = 1; i < 10; i++) if (Math.abs(LV[i]-w[k]) < Math.abs(LV[b0]-w[k])) b0 = i; q[k] = b0; }
      prows.forEach((r, n) => { let d = 0; for (let i = 0; i < r.length; i += 2) d += LV[q[r[i]]] * r[i+1]; dot[n] = d; cn[n] = f(sg[n]*d); });
      for (let imp = 1; imp;) {
        imp = 0;
        for (let k = 0; k < nDig; k++) {
          let bl = q[k], bg = -1e-9;
          for (let l = 0; l < 10; l++) if (l != q[k]) {
            const d = LV[l] - LV[q[k]], ix = idx[k];
            let g = 0; for (let i = 0; i < ix.length; i += 2) { const n = ix[i]; g += f(sg[n]*(dot[n]+d*ix[i+1])) - cn[n]; }
            if (g < bg) { bg = g; bl = l; }
          }
          if (bl != q[k]) {
            const d = LV[bl] - LV[q[k]], ix = idx[k];
            for (let i = 0; i < ix.length; i += 2) { const n = ix[i]; dot[n] += d*ix[i+1]; cn[n] = f(sg[n]*dot[n]); }
            q[k] = bl; imp = 1;
          }
        }
      }
      let tot = 0; for (let n = 0; n < N; n++) tot += cn[n];
      tot /= Math.log(141.56);
      const code = baseCode + dCode;
      if (tot + code < best.est) best = {est: tot + code, data: tot, code, fName, digs: [...q].join(''), perm};
    }
  }
  console.log(`${label.padEnd(18)} code=${best.code} data=${best.data.toFixed(2)} (${best.fName}) est=${best.est.toFixed(2)} digs="${best.digs}" arr=[${best.perm.map(i=>names[i]).join(',')}]`);
}
