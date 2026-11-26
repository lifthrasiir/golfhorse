// T-byte cost of folding c/q/k into the digit map: elements [hole, perm of {c,q,k}, s0..s3], mapping A ([,V,x]: 0 ign,1 cls,2 ex) or B ([x,V]: 0 ex,1 cls,2 ign)
const st = JSON.parse(require('fs').readFileSync('../c/final.st.json'));
const bad = v => [34, 92, 10, 13].includes(v);
const by = v => v < 128 ? 1 : v < 2048 ? 2 : 3;
const ft = st.feats.map(sp => { const [cm, fl, ps] = sp.split('/'); return { c: cm == 1 ? 'ex' : 'ign', q: fl == 'q' ? 'ex' : 'ign', k: fl == 'k' ? 'ex' : 'ign', p: [...ps].map(x => ['ign', 'cls', 'ex'][x]) }; });
const MAP = { A: { ign: 0, cls: 1, ex: 2 }, B: { ex: 0, cls: 1, ign: 2 } };
const res = [];
for (const m of 'AB') for (const ord of ['cqk', 'ckq', 'qck', 'qkc', 'kcq', 'kqc']) {
  const codes = ft.map(f => [...ord].map(x => f[x]).concat(f.p).reduce((a, s) => a * 3 + MAP[m][s], 0));
  let best = [1e9];
  for (let b = 0; b <= Math.min(...codes); b++) { const cs = codes.map(c => c - b); if (cs.some(bad)) continue; const t = cs.reduce((a, c) => a + by(c), 0); if (t < best[0]) best = [t, b]; }
  res.push([best[0], m, ord, 'base', best[1]]);
}
res.sort((a, b) => a[0] - b[0]); for (const r of res) console.log(r.join(' '));
