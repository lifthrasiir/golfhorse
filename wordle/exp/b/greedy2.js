// greedy add/remove/swap-lite with byte cost of T chars. node greedy2.js rounds out.json [start.json]
// POOL env: comma list of aux names ('' = base family). Objective = data + T bytes.
const { T0 } = require(process.env.MODEL || './bfs.js'); const { run, close } = require('./par.js')(+(process.env.NW || 9));
const fs = require('fs');
const POOL = (process.env.POOL ?? ',noc').split(',');
const bad = v => [34, 92, 10, 13].includes(v);
const fb = ([v, a]) => a === '' ? (v < 128 ? 1 : 2) : 2;
const tb = fs2 => fs2.reduce((s, f) => s + fb(f), 0);
let cur = process.argv[4] ? JSON.parse(fs.readFileSync(process.argv[4])) : T0;
const k = f => f.join('/');
(async () => {
  let [base] = await run([{ feats: cur }]); base += tb(cur); console.log('start', base.toFixed(1), cur.length);
  for (let r = 0; r < +process.argv[2]; r++) {
    const jobs = [];
    cur.forEach((f, i) => jobs.push({ d: 'rm ' + k(f), feats: cur.filter((_, j) => j != i) }));
    const ck = new Set(cur.map(k));
    for (const a of POOL) for (let v = 0; v < 243; v++) if (!ck.has(k([v, a])) && !(a === '' && bad(v))) jobs.push({ d: 'add ' + v.toString(3).padStart(5, '0') + '/' + a, feats: [...cur, [v, a]] });
    const res = (await run(jobs)).map((x, i) => x + tb(jobs[i].feats));
    const o = res.map((x, i) => [x, i]).sort((a, b) => a[0] - b[0]);
    console.log('round', r, o.slice(0, 5).map(([x, i]) => jobs[i].d + ' ' + x.toFixed(1)).join(' | '));
    if (o[0][0] > base - 0.3) break;
    base = o[0][0]; cur = jobs[o[0][1]].feats;
    fs.writeFileSync(process.argv[3], JSON.stringify(cur));
  }
  close();
})();
