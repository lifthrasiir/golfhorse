// greedy add/remove over [v,aux] features. node greedy.js rounds [start.json]
const { T0, AUX } = require('./bfs.js'); const { run, close } = require('./par.js')();
const fs = require('fs');
const vs = []; for (let f = 0; f < 3; f++) { vs.push(f * 81); for (let p = 0; p < 4; p++) for (let d = 1; d < 3; d++) vs.push(f * 81 + d * 3 ** (3 - p)); }
const aux = Object.keys(AUX).filter(a => a);
let cur = process.argv[3] ? JSON.parse(fs.readFileSync(process.argv[3])) : T0;
const k = f => f.join('/');
(async () => {
  let [base] = await run([{ feats: cur }]); console.log('start', base.toFixed(1));
  for (let r = 0; r < +process.argv[2]; r++) {
    const jobs = [];
    cur.forEach((f, i) => jobs.push({ d: 'rm ' + k(f), feats: cur.filter((_, j) => j != i) }));
    const ck = new Set(cur.map(k));
    for (const a of aux) for (const v of vs) if (!ck.has(k([v, a]))) jobs.push({ d: 'add ' + v.toString(3).padStart(5, '0') + '/' + a, feats: [...cur, [v, a]] });
    const res = await run(jobs);
    const o = res.map((x, i) => [x, i]).sort((a, b) => a[0] - b[0]);
    console.log('round', r, o.slice(0, 5).map(([x, i]) => jobs[i].d + ' ' + x.toFixed(1)).join(' | '));
    if (o[0][0] > base - 0.3) break;
    base = o[0][0]; cur = jobs[o[0][1]].feats;
    fs.writeFileSync('greedy.json', JSON.stringify(cur));
  }
  close();
})();
