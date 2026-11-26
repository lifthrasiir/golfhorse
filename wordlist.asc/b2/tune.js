// coordinate-descent tuner over numeric constants of a template. usage: node tune.js base.tmpl.js
// parameters are given as [name, regex-with-one-group-to-replace, candidates...]
const fs = require('fs'), { execFile } = require('child_process');
const dir = __dirname + '/var/';const PP=+(process.env.P||3);
const base = fs.readFileSync(process.argv[2], 'utf8');
const P = JSON.parse(fs.readFileSync(process.argv[3], 'utf8')); // [{n, re, vals:[..]}]
const cache = {}; try { Object.assign(cache, JSON.parse(fs.readFileSync(dir + 'cache.json'))); } catch (e) {}
const mk = cur => { let t = base; for (const p of P) { const re = new RegExp(p.re); if (!re.test(t)) throw 'no match ' + p.n; t = t.replace(re, (m, g) => m.replace(g, cur[p.n])); } return t; };
const run = (cur) => new Promise(res => {
  const t = mk(cur); if (cache[t]) return res(cache[t]);
  const f = dir + 'tune' + Math.random().toString(36).slice(2) + '.tmpl.js'; fs.writeFileSync(f, t);
  execFile('node', ['--max-old-space-size=4000', __dirname + '/lib.js', f], (e, so) => {
    fs.unlinkSync(f); const m = /ideal144 (\d+)/.exec(so); const v = m ? +m[1] : 1e9; cache[t] = v;
    fs.writeFileSync(dir + 'cache.json', JSON.stringify(cache)); res(v); });
});
(async () => {
  const cur = {}; for (const p of P) cur[p.n] = p.vals[0];
  let best = await run(cur); console.log('start', JSON.stringify(cur), best);
  for (let improved = true; improved;) {
    improved = false;
    for (const p of P) {
      const cands = p.vals.filter(v => v !== cur[p.n]);
      for (let i = 0; i < cands.length; i += PP) {
        const batch = cands.slice(i, i + PP);
        const rs = await Promise.all(batch.map(v => run({ ...cur, [p.n]: v })));
        rs.forEach((r, k) => console.log(' ', p.n, batch[k], r));
        const k = rs.indexOf(Math.min(...rs));
        if (rs[k] < best) { best = rs[k]; cur[p.n] = batch[k]; improved = true; console.log('IMP', JSON.stringify(cur), best); if (process.env.OUT) fs.writeFileSync(process.env.OUT, mk(cur)); }
      }
    }
  }
  console.log('final', JSON.stringify(cur), best);
})();
