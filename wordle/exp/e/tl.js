// T-byte cost of LSB-first digit layouts for a state's feats (feats are "cqkpppp" in mapping B: 0 ex,1 cls,2 ign)
const st = JSON.parse(require('fs').readFileSync(process.argv[2]));
const bad = v => v < 0 || [34, 92, 10, 13].includes(v), by = v => bad(v) ? 99 : v < 128 ? 1 : v < 2048 ? 2 : 3;
const maps = { 'x,V': { 0: 0, 1: 1, 2: 2 }, 'V,x': { 0: 1, 1: 0, 2: 2 }, ',x,V': { 0: 1, 1: 2, 2: 0 }, ',V,x': { 0: 2, 1: 1, 2: 0 }, 'x,,V': { 0: 0, 1: 2, 2: 1 }, 'V,,x': { 0: 2, 1: 0, 2: 1 } };
const res = [];
for (const [mn, m] of Object.entries(maps)) for (const ord of ['012', '021', '102', '120', '201', '210']) {
  const vs = st.feats.map(f => { const d = [...ord].map(i => f[i]).concat([...f.slice(3)]).map(x => m[x]); return d.reduce((a, x, i) => a + x * 3 ** i, 0); });
  res.push([vs.reduce((a, v) => a + by(v), 0), mn, ord, 'K=0']);
  for (let K = -2048; K <= 2187; K++) { const t = vs.reduce((a, v) => a + by(v + K), 0); if (t < 99) res.push([t, mn, ord, 'K=' + K]); }
}
res.sort((a, b) => a[0] - b[0]);
console.log(res.filter(r => r[3] == 'K=0').slice(0, 8).map(r => r.join(' ')).join('\n')); console.log('--'); console.log(res.slice(0, 5).map(r => r.join(' ')).join('\n'));
