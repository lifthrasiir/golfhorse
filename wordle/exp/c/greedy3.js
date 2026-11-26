// greedy add/remove over the extended family. node greedy3.js rounds out.json scan.json [start.json]
// env: FLAGS (allowed flags, comma list), NOEQ=1 (no "equals c" positions), NOCV=1, TOP (candidates kept from the scan), TB (bytes per feature)
const fs = require('fs'); const { T0 } = require('./m2.js'); const { run, close } = require('./par2.js')(9);
const flags = process.env.FLAGS != null ? process.env.FLAGS.split(',') : null, TOP = +(process.env.TOP || 1200), TB = +(process.env.TB || 2);
const ok = sp => { const [cm, f, p] = sp.split('/'); return (!flags || flags.includes(f)) && !(process.env.NOEQ && p.includes('3')) && !(process.env.NOCV && cm == 2); };
const cand = JSON.parse(fs.readFileSync(process.argv[4])).map(x => x[1]).filter(ok).slice(0, TOP);
let cur = process.argv[5] ? JSON.parse(fs.readFileSync(process.argv[5])) : T0;
(async () => {
  let [base] = await run([{ feats: cur }]); base += TB * cur.length; console.log('start', base.toFixed(1), cur.length);
  for (let r = 0; r < +process.argv[2]; r++) {
    const jobs = [];
    cur.forEach((f, i) => jobs.push({ d: 'rm ' + f, feats: cur.filter((_, j) => j != i) }));
    for (const sp of cand) if (!cur.includes(sp)) jobs.push({ d: 'add ' + sp, feats: [...cur, sp] });
    const res = (await run(jobs)).map((x, i) => x + TB * jobs[i].feats.length);
    const o = res.map((x, i) => [x, i]).sort((a, b) => a[0] - b[0]);
    console.log('round', r, o.slice(0, 4).map(([x, i]) => jobs[i].d + ' ' + x.toFixed(1)).join(' | '));
    if (o[0][0] > base - 0.3) break;
    base = o[0][0]; cur = jobs[o[0][1]].feats;
    fs.writeFileSync(process.argv[3], JSON.stringify(cur));
  }
  close();
})();
