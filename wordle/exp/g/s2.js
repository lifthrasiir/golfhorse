// Finer joint search: node s.js state.json ; state {feats, Z, Y, lr}. Objective data + T bytes + P bytes. env NW, TH (accept threshold)
const { Worker } = require('worker_threads'); const fs = require('fs');
const sf = process.argv[2]; let st = JSON.parse(fs.readFileSync(sf)); st.lr = st.lr || 650;
const BASE = +(process.env.BASE || 122), TH = +(process.env.TH || .02);
const bad = v => v < 0 || [34, 92, 10, 13].includes(v), by = v => v < 128 ? 1 : v < 2048 ? 2 : 3;
const { code } = require('../e/mk.js'), tb = sp => by(code(sp)), BADZ = z => z < 0 || z > 126 || [34, 92, 10, 13].includes(z);
const ws = [...Array(+(process.env.NW || 8))].map(() => new Worker(__dirname + '/' + (process.env.WK || 'r.js')));
const run = jobs => new Promise(res => { const out = []; let q = 0, done = 0; if (!jobs.length) return res(out);
  ws.forEach(w => { const nx = () => { if (q < jobs.length) { const j = q++; w.once('message', r => { out[j] = r; if (++done == jobs.length) res(out); else nx(); }); w.postMessage(jobs[j]); } }; nx(); }); });
const obj = (c, s) => c + s.feats.reduce((a, f) => a + tb(f), 0) + s.Z.length;
const ev = async L => (L = L.map(s => ({ ...st, ...s })), await run(L.map(s => ({ feats: s.feats, Z: s.Z, Y: s.Y || st.Y, lr: s.lr || st.lr, opt: st.opt })))).map((c, i) => obj(c, L[i]));
const all = []; for (let v = 0; v < 2187; v++) { const sp = v.toString(3).padStart(7, '0'); if (!bad(code(sp))) all.push(sp); }
let best;
const save = () => fs.writeFileSync(sf, JSON.stringify(st));
const log = (...a) => console.log(new Date().toTimeString().slice(0, 8), ...a);
const pick = async (cands, tag) => { if (!cands.length) return false; const r = await ev(cands); let bi = -1;
  r.forEach((v, i) => { if (v < best - TH && (bi < 0 || v < r[bi])) bi = i; });
  if (bi < 0) return false; best = r[bi]; st = { ...st, ...cands[bi] }; save(); log(tag, best.toFixed(2), cands[bi].note || ''); return true; };
const withF = (j, f, z) => { const feats = [...st.feats], Z = [...st.Z]; feats[j] = f; Z[j] = z; return { feats, Z }; };
(async () => {
  [best] = await ev([st]); log('start', best.toFixed(2));
  let addTop = [];
  for (let round = 0; ; round++) {
    let any = false;
    // removals
    any = await pick(st.feats.map((f, i) => ({ feats: st.feats.filter((_, j) => j != i), Z: st.Z.filter((_, j) => j != i), note: 'rm ' + f })), 'rm') || any;
    // single-digit mutations, z kept and z +-11/+-1
    const mu = []; st.feats.forEach((sp, j) => { for (let k = 0; k < 7; k++) for (const g of '012') if (g != sp[k]) { const n = sp.slice(0, k) + g + sp.slice(k + 1);
      if (all.includes(n) && !st.feats.includes(n)) for (const dz of [0]) mu.push({ ...withF(j, n, st.Z[j] + dz), note: 'mut ' + sp + '->' + n }); } });
    any = await pick(mu, 'mut') || any;
    // z tune
    for (let j = 0; j < st.feats.length; j++) { const c = [];
      for (const m of [1, 2, 3, 11, 22, 10, 12, 9, 13]) for (const z of [st.Z[j] + m, st.Z[j] - m]) if (!BADZ(z)) c.push({ ...withF(j, st.feats[j], z), note: 'z' + j + ' ' + z });
      any = await pick(c, 'z') || any; }
    // lr
    any = await pick([600, 625, 675, 700].map(lr => ({ lr: Math.round(st.lr * lr / 650), note: 'lr' })), 'lr') || any;
    // swaps: replace context j by one of the top add candidates (z from their scan)
    if (addTop.length) { const c = []; st.feats.forEach((f, j) => addTop.forEach(([sp, z]) => { if (!st.feats.includes(sp)) c.push({ ...withF(j, sp, z), note: 'swap ' + f + '->' + sp }); })); any = await pick(c, 'swap') || any; }
    if (any) continue;
    // additions
    const PRE = [80, 68, 27, 113, 57, 93];
    const cand = all.filter(sp => !st.feats.includes(sp)), jobs = [];
    for (const sp of cand) for (const z of PRE) jobs.push([sp, z]);
    const ar = await ev(jobs.map(([sp, z]) => ({ feats: [...st.feats, sp], Z: [...st.Z, z] })));
    const bs = new Map(); ar.forEach((v, i) => { const sp = jobs[i][0]; if (!bs.has(sp) || bs.get(sp)[0] > v) bs.set(sp, [v, jobs[i][1]]); });
    const top = [...bs].sort((a, b) => a[1][0] - b[1][0]);
    addTop = top.slice(0, 40).map(([sp, [, z]]) => [sp, z]);
    log('add scan', top.slice(0, 5).map(([s, v]) => s + ' ' + v[0].toFixed(1)).join(' | '));
    const j2 = []; for (const [sp] of top.slice(0, 10)) for (let z = 0; z < 127; z++) if (!BADZ(z)) j2.push({ feats: [...st.feats, sp], Z: [...st.Z, z], note: 'add ' + sp + ' z=' + z });
    if (await pick(j2, 'add')) continue;
    // swaps with the fresh list
    const c = []; st.feats.forEach((f, j) => addTop.forEach(([sp, z]) => c.push({ ...withF(j, sp, z), note: 'swap ' + f + '->' + sp })));
    if (await pick(c, 'swap')) continue;
    break;
  }
  log('final', best.toFixed(2), JSON.stringify(st)); process.exit(0);
})();
