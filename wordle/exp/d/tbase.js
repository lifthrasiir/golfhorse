const st = JSON.parse(require('fs').readFileSync(process.argv[2]));
const bad = v => v < 0 || [34, 92, 10, 13].includes(v), by = v => v < 128 ? 1 : v < 2048 ? 2 : 3;
const res = [];
for (const ord of ['012', '021', '102', '120', '201', '210']) {
  const codes = st.feats.map(f => parseInt([...ord].map(i => f[i]).join('') + f.slice(3), 3));
  for (let b = 0; b <= Math.min(...codes); b++) { const cs = codes.map(c => c - b); if (cs.some(bad)) continue; res.push([cs.reduce((a, c) => a + by(c), 0), ord, b]); }
}
res.sort((a, b) => a[0] - b[0]); console.log(res.slice(0, 5).map(r => r.join(' ')).join('\n'));
