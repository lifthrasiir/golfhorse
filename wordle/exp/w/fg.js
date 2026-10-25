// greedy add/remove/swap using fast.js. node fg.js tmpl [opts json]
const fs = require('fs'); const { cost, col } = require('./fast.js');
const t = fs.readFileSync(process.argv[2], 'utf8');
let cur = [...t.match(/T=\[\.\.\."([^"]*)"\]/)[1]].map(c => c.charCodeAt());
const opt = JSON.parse(process.argv[3] || '{}');
const bad = v => [34, 92, 10, 13].includes(v);
const sz = f => cost(f, opt) / Math.log2(141) + f.reduce((a, v) => a + (v < 128 ? 1 : 2), 0);
for (let v = 0; v < 243; v++) col(v);
let base = sz(cur); console.log('start', base.toFixed(2), cur.length);
for (let r = 0; r < 40; r++) {
  let best = null;
  const tryf = (f, d) => { const s = sz(f); if (!best || s < best[0]) best = [s, f, d]; };
  for (let i = 0; i < cur.length; i++) tryf(cur.filter((_, j) => j != i), 'rm ' + cur[i]);
  for (let v = 0; v < 243; v++) if (!cur.includes(v) && !bad(v)) tryf([...cur, v], 'add ' + v);
  if (best[0] >= base - 0.05 && opt.swap) {
    for (let i = 0; i < cur.length; i++) for (let v = 0; v < 243; v++) if (!cur.includes(v) && !bad(v)) { const f = cur.slice(); f[i] = v; tryf(f, 'swap ' + cur[i] + '->' + v); }
  }
  if (best[0] >= base - 0.05) break;
  base = best[0]; cur = best[1];
  console.log(r, best[2], base.toFixed(2), JSON.stringify(cur));
}
console.log('final', base.toFixed(2), JSON.stringify(cur));
