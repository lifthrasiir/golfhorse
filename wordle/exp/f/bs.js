// binary-family joint search (digits 0 exact / 2 ignored). node bs.js state.json ; objective data + feats (1 B T + 1 B P each)
const fs = require('fs'); const { run, end } = require('./pool.js');
const sf = process.argv[2]; let st = JSON.parse(fs.readFileSync(sf));
const BADZ = z => z < 0 || z > 126 || [34, 92, 10, 13].includes(z);
const obj = (c, s) => c + 2 * s.feats.length;
const ev = async L => { L = L.map(s => ({ ...st, ...s })); const r = await run(L); return r.map((c, i) => obj(c, L[i])); };
const all = []; for (let v = 0; v < 128; v++) all.push([...Array(7)].map((_, i) => v >> i & 1 ? '2' : '0').join(''));
const log = (...a) => console.log(new Date().toTimeString().slice(0, 8), ...a);
let best; const save = () => fs.writeFileSync(sf, JSON.stringify(st));
const pick = async (c, tag) => { if (!c.length) return false; const r = await ev(c); let bi = -1; r.forEach((v, i) => { if (v < best - .02 && (bi < 0 || v < r[bi])) bi = i; });
  if (bi < 0) return false; best = r[bi]; st = { ...st, ...c[bi] }; delete st.note; save(); log(tag, best.toFixed(2), c[bi].note || ''); return true; };
const withF = (j, f, z) => { const feats = [...st.feats], Z = [...st.Z]; feats[j] = f; Z[j] = z; return { feats, Z }; };
(async () => {
  [best] = await ev([{}]); log('start', best.toFixed(2));
  for (;;) { let any = false;
    any = await pick(st.feats.map((f, i) => ({ feats: st.feats.filter((_, j) => j != i), Z: st.Z.filter((_, j) => j != i), note: 'rm ' + f })), 'rm') || any;
    const mu = []; st.feats.forEach((sp, j) => { for (let k = 0; k < 7; k++) { const n = sp.slice(0, k) + (sp[k] == '0' ? '2' : '0') + sp.slice(k + 1); if (!st.feats.includes(n)) mu.push({ ...withF(j, n, st.Z[j]), note: 'mut ' + sp + '->' + n }); } });
    any = await pick(mu, 'mut') || any;
    for (let j = 0; j < st.feats.length; j++) { const c = []; for (const m of [1, 2, 3, 11, 22, 10, 12]) for (const z of [st.Z[j] + m, st.Z[j] - m]) if (!BADZ(z)) c.push({ ...withF(j, st.feats[j], z), note: 'z' + j + ' ' + z }); any = await pick(c, 'z') || any; }
    any = await pick([.9, 1.1].map(f => ({ lr: Math.round(st.lr * f), note: 'lr' })), 'lr') || any;
    if (any) continue;
    const jobs = []; for (const sp of all) if (!st.feats.includes(sp)) for (const z of [27, 57, 80, 93, 113]) jobs.push({ feats: [...st.feats, sp], Z: [...st.Z, z], note: 'add ' + sp + ' ' + z });
    if (await pick(jobs, 'add')) continue;
    break; }
  log('final', best.toFixed(2), JSON.stringify(st)); end();
})();
