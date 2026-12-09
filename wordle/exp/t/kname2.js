// node kname2.js wins.json [CNT] : for each wins entry, rename the tail variable (first identifier after DATA*/) to every free name
const fs = require('fs'); const { tmpl, buildH } = require('./mkh.js');
let ws = JSON.parse(fs.readFileSync(process.argv[2], 'utf8')); if (!Array.isArray(ws)) ws = [ws];
ws = ws.slice(0, +(process.argv[3] || 99));
const ren = (t, a, b) => t.split(/("[^"]*")/).map((p, i) => i % 2 ? p : p.replace(new RegExp('\\b' + a.replace('$', '\\$') + '\\b', 'g'), b)).join('');
let best = 1e9;
for (const w of ws) {
  const t = tmpl(w); const N = t.match(/DATA\*\/[^A-Za-z_$]*([A-Za-z_$])/)[1];
  const code = t.replace(/"[^"]*"/g, '""');
  const used = new Set(code.match(/[A-Za-z_$][A-Za-z0-9_$]*/g).filter(x => x.length == 1));
  const names = [...'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_$'].filter(n => !used.has(n) || n == N);
  const res = {};
  for (const n of names) {
    const t2 = ren(t, N, n);
    let r; try { r = buildH(t2, w); } catch (e) { console.log('err', n, String(e).slice(0, 80)); continue; }
    if (!r) continue; res[r.total] = (res[r.total] || '') + n;
    if (r.total < best) { best = r.total; fs.writeFileSync('kn_best.js', r.prog); fs.writeFileSync('kn_best.tmpl.js', t2); }
  }
  console.log(w.total, w.ideal.toFixed(2), 'tailvar', N, JSON.stringify(res));
}
console.log('best', best);
