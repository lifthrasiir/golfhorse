// cost breakdown by depth and bit, plus "after last child" zeros
const fs = require('fs'); const st = JSON.parse(fs.readFileSync(process.argv[2]));
const { trace } = require('../../build/lib.js'); const { execSync } = require('child_process');
const r = trace(fs.readFileSync(process.argv[3], 'utf8'));
// reconstruct D order
const W = fs.readFileSync(__dirname + '/../../wordle.txt', 'utf8').trim().split('\n'); const pre = [1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n))));
const D = []; (function rec(s) { let k = 0; const st0 = D.length; for (const c of st.Y) { const b = pre[s.length].has(s + c) ? 1 : 0; D.push({ s, c, k, b }); if (b) { if (s.length < 4) rec(s + c); k++; } } })('');
// mark trailing zeros: zeros after the last child of their node
const last = new Map(); D.forEach((d, i) => { if (d.b) last.set(d.s, d.c); });
const tot = {}; D.forEach((d, i) => { const p = 1 / r.Q[i], c = -Math.log2(d.b ? p : 1 - p) / Math.log2(144);
  const tr = !d.b && st.Y.indexOf(d.c) > st.Y.indexOf(last.get(d.s) || 'u') ? 'tail0' : d.b ? 'one' : 'mid0';
  const k = d.s.length + ' ' + tr; tot[k] = (tot[k] || [0, 0]); tot[k][0] += c; tot[k][1]++; });
Object.keys(tot).sort().forEach(k => console.log(k.padEnd(10), tot[k][0].toFixed(1).padStart(8), String(tot[k][1]).padStart(7)));
