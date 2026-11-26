// Joint search over the folded family. node jo3.js state.json [rounds]
// state {feats:[7-digit mapping-B strings "cqkpppp"], Z, Y}; objective data + T bytes (code-BASE) + P bytes
const { Worker, isMainThread, parentPort } = require('worker_threads');
const fs = require('fs');
const BASE = +(process.env.BASE || 122), LR = +(process.env.LR || 700), A0 = +(process.env.A0 || .2), W0 = +(process.env.W0 || .04);
const bad = v => v < 0 || [34, 92, 10, 13].includes(v);
const by = v => v < 128 ? 1 : v < 2048 ? 2 : 3;
const tb = sp => by(parseInt(sp, 3) - BASE);
const zb = z => z < 128 ? 1 : 2, BADZ = z => [34, 92, 10, 13].includes(z);
if (!isMainThread) {
  const W = fs.readFileSync(__dirname + '/../../wordle.txt', 'utf8').trim().split('\n');
  const pre = [1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n))));
  let Y, D, N, Bt, cache = new Map();
  const setY = y => { Y = y; D = []; (function rec(s) { let k = 0, q; for (const c of Y) { const b = pre[s.length].has(s + c) ? 1 : 0; D.push({ s, c, k, q, b }); if (b) { if (s.length < 4) rec(s + c); k++; q = c; } } })(''); N = D.length; Bt = Int8Array.from(D, d => d.b); cache = new Map(); };
  const V = x => Y.search(x) < 6;
  const col = sp => { let o = cache.get(sp); if (o) return o;
    const m = new Map(); o = new Int32Array(N);
    for (let i = 0; i < N; i++) { const d = D[i], el = [d.c, d.q, d.k, ...d.s]; let key = '';
      for (let j = 0; j < el.length; j++) { const x = el[j], g = sp[j]; key += (g == 0 ? x : g == 1 ? V(x) : '') + ','; }
      let id = m.get(key); if (id === undefined) m.set(key, id = m.size); o[i] = id; }
    o.n = m.size; if (cache.size > 400) cache.clear(); cache.set(sp, o); return o; };
  const cost = (feats, Z) => {
    const n = feats.length, cols = feats.map(col), cnt = cols.map(c => new Float64Array(2 * c.n));
    const I = Z.map(z => 2 ** (2 - z % 11)), A1 = Z.map(z => 3 ** (5 - z / 11));
    const wts = new Float64Array(10 * n).fill(W0), lg = new Float64Array(n), ix = new Int32Array(n);
    let bits = 0;
    for (let i = 0; i < N; i++) { const d = D[i], o = (d.s.length * 2 + !d.k) * n; let t = 1;
      for (let j = 0; j < n; j++) { const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k; const y = (c[k] * I[j] + A0) / (c[k + 1] + A1[j]); lg[j] = Math.log(y); t *= y ** wts[o + j]; }
      const p = 1 / (1 + t), b = Bt[i]; bits -= Math.log2(b ? p : 1 - p);
      for (let j = 0; j < n; j++) { wts[o + j] -= (b - p) * lg[j] / LR; cnt[j][ix[j] + b]++; } }
    return bits / Math.log2(144);
  };
  parentPort.on('message', j => { if (j.Y !== Y) setY(j.Y); parentPort.postMessage(cost(j.feats, j.Z)); });
} else {
  const sf = process.argv[2], rounds = +(process.argv[3] || 40);
  let st = JSON.parse(fs.readFileSync(sf));
  const NW = +(process.env.NW || 9);
  const ws = [...Array(NW)].map(() => new Worker(__filename));
  const run = jobs => new Promise(res => { const out = []; let q = 0, done = 0; if (!jobs.length) return res(out);
    ws.forEach(w => { const nx = () => { if (q < jobs.length) { const j = q++; w.once('message', r => { out[j] = r; if (++done == jobs.length) res(out); else nx(); }); w.postMessage(jobs[j]); } }; nx(); }); });
  const obj = (c, f, Z) => c + f.reduce((a, s) => a + tb(s), 0) + Z.reduce((a, z) => a + zb(z), 0);
  const ev = async L => (await run(L.map(([feats, Z]) => ({ feats, Z, Y: st.Y })))).map((c, i) => obj(c, L[i][0], L[i][1]));
  const okf = sp => !bad(parseInt(sp, 3) - BASE) && sp.slice(0, 3) != '222' || (!bad(parseInt(sp, 3) - BASE));
  const save = () => fs.writeFileSync(sf, JSON.stringify(st));
  let [best] = await_(); function await_() { return [0]; }
  (async () => {
    [best] = await ev([[st.feats, st.Z]]); console.log('start', best.toFixed(2), st.feats.length);
    const tune = async full => { for (;;) { const b0 = best;
      for (let j = 0; j < st.feats.length; j++) {
        let cand = []; if (full) for (let z = 0; z < 125; z++) cand.push(z); else for (const m of [1, 2, 11, 22, 10, 12]) cand.push(st.Z[j] + m, st.Z[j] - m);
        cand = cand.filter(z => z >= 0 && z < 125 && !BADZ(z) && z != st.Z[j]);
        const r = await ev(cand.map(z => [st.feats, st.Z.map((x, i) => i == j ? z : x)]));
        let bi = -1; r.forEach((v, i) => { if (v < best - 0.005) { best = v; bi = i; } }); if (bi >= 0) st.Z[j] = cand[bi]; }
      save(); if (best > b0 - 0.2) break; } console.log(full ? 'tuneF' : 'tune', best.toFixed(2)); };
    const all = []; for (let v = 0; v < 2187; v++) { const sp = v.toString(3).padStart(7, '0'); if (!bad(v - BASE)) all.push(sp); }
    for (let r = 0; r < rounds; r++) {
      const b0 = best;
      // removals
      const rm = await ev(st.feats.map((_, i) => [st.feats.filter((_, j) => j != i), st.Z.filter((_, j) => j != i)]));
      let bi = rm.indexOf(Math.min(...rm));
      if (rm[bi] < best - 0.1) { console.log('rm', st.feats[bi], rm[bi].toFixed(2)); best = rm[bi]; st.feats.splice(bi, 1); st.Z.splice(bi, 1); save(); await tune(false); continue; }
      // mutations: change one digit of one feature (keep z, then also z +-)
      const mu = []; st.feats.forEach((sp, j) => { for (let k = 0; k < 7; k++) for (const g of '012') if (g != sp[k]) { const n = sp.slice(0, k) + g + sp.slice(k + 1); if (all.includes(n) && !st.feats.includes(n)) mu.push([j, n]); } });
      const mr = await ev(mu.map(([j, n]) => [st.feats.map((x, i) => i == j ? n : x), st.Z]));
      bi = mr.indexOf(Math.min(...mr));
      if (mr[bi] < best - 0.1) { const [j, n] = mu[bi]; console.log('mut', st.feats[j], '->', n, mr[bi].toFixed(2)); best = mr[bi]; st.feats[j] = n; save(); await tune(false); continue; }
      // additions: presets then full z for top 8
      const PRE = (process.env.PRE || '80,68,27,113').split(',').map(Number);
      const cand = all.filter(sp => !st.feats.includes(sp)), jobs = [];
      for (const sp of cand) for (const z of PRE) jobs.push([sp, z]);
      const ar = await ev(jobs.map(([sp, z]) => [[...st.feats, sp], [...st.Z, z]]));
      const bs = new Map(); ar.forEach((v, i) => { const sp = jobs[i][0]; if (!bs.has(sp) || bs.get(sp) > v) bs.set(sp, v); });
      const top = [...bs].sort((a, b) => a[1] - b[1]).slice(0, 8);
      console.log('add scan', top.slice(0, 5).map(([s, v]) => s + ' ' + v.toFixed(1)).join(' | '));
      const j2 = []; for (const [sp] of top) for (let z = 0; z < 125; z++) if (!BADZ(z)) j2.push([sp, z]);
      const r2 = await ev(j2.map(([sp, z]) => [[...st.feats, sp], [...st.Z, z]]));
      bi = r2.indexOf(Math.min(...r2));
      if (r2[bi] < best - 0.1) { console.log('add', j2[bi].join(' z='), r2[bi].toFixed(2)); best = r2[bi]; st.feats.push(j2[bi][0]); st.Z.push(j2[bi][1]); save(); await tune(false); }
      if (best > b0 - 0.1) break;
    }
    await tune(true);
    console.log('final', best.toFixed(2), JSON.stringify(st)); process.exit(0);
  })();
}
