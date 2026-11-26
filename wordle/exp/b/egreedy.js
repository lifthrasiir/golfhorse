// greedy over letter feats LF (0..80) and count feats CF (0..80); objective data + 1B/feature. node egreedy.js rounds out.json [start.json]
const { run, close } = require('./epar.js')(); const fs = require('fs');
const T = [0, 44, 49, 178, 2, 53, 66, 8, 41, 212, 80, 1, 152, 74, 89, 242, 5, 82, 161, 181, 122, 121, 164, 86];
let st = process.argv[4] ? JSON.parse(fs.readFileSync(process.argv[4])) : { LF: [...new Set(T.map(v => v % 81))], CF: [80, 79, 78, 0, 26, 8, 2, 72] };
const opts = JSON.parse(process.env.OPTS || '{"clr":400}');
const sc = (r, j) => r + j.LF.length + j.CF.length;
(async () => {
  let [b] = await run([{ ...st, opts }]); let base = sc(b, st); console.log('start', base.toFixed(1));
  for (let r = 0; r < +process.argv[2]; r++) {
    const jobs = [];
    for (const K of ['LF', 'CF']) { st[K].forEach((v, i) => jobs.push({ d: 'rm' + K + ' ' + v.toString(3), ...st, [K]: st[K].filter((_, j) => j != i), opts }));
      for (let v = 0; v < 81; v++) if (!st[K].includes(v)) jobs.push({ d: 'add' + K + ' ' + v.toString(3).padStart(4, '0'), ...st, [K]: [...st[K], v], opts }); }
    const res = (await run(jobs)).map((x, i) => sc(x, jobs[i]));
    const o = res.map((x, i) => [x, i]).sort((a, b) => a[0] - b[0]);
    console.log('round', r, o.slice(0, 5).map(([x, i]) => jobs[i].d + ' ' + x.toFixed(1)).join(' | '));
    if (o[0][0] > base - 0.3) break;
    base = o[0][0]; const J = jobs[o[0][1]]; st = { LF: J.LF, CF: J.CF };
    fs.writeFileSync(process.argv[3], JSON.stringify(st));
  }
  close();
})();
