// all single additions from the extended family; node scan2.js out.json [cur.json]
const fs = require('fs'); const { T0 } = require('./m2.js'); const { run, close } = require('./par2.js')(9);
const cur = process.argv[3] ? JSON.parse(fs.readFileSync(process.argv[3])) : T0;
const flags = (process.env.FLAGS || ',q,k,q1,q2,Lc,Lm,pk3,pq,psn,dbl,psc').split(',');
const P = []; for (let v = 0; v < 256; v++) P.push(v.toString(4).padStart(4, '0'));
(async () => {
  const [base] = await run([{ feats: cur }]); console.log('base', base.toFixed(2));
  const jobs = [];
  for (const f of flags) for (const cm of [0, 1, 2]) for (const p of P) { const sp = cm + '/' + f + '/' + p; if (!cur.includes(sp)) jobs.push(sp); }
  const r = await run(jobs.map(sp => ({ feats: [...cur, sp] })));
  const o = r.map((x, i) => [+(x - base).toFixed(2), jobs[i]]).sort((a, b) => a[0] - b[0]);
  fs.writeFileSync(process.argv[2], JSON.stringify(o));
  console.log(o.slice(0, 40).map(x => x.join(' ')).join('\n'));
  for (const f of flags) console.log('flag', f.padEnd(4), o.filter(x => x[1].split('/')[1] == f).slice(0, 5).map(x => x.join(' ')).join(' | '));
  for (const cm of [0, 1, 2]) console.log('cm', cm, o.filter(x => x[1][0] == cm).slice(0, 5).map(x => x.join(' ')).join(' | '));
  console.log('eq', o.filter(x => x[1].split('/')[2].includes('3')).slice(0, 8).map(x => x.join(' ')).join(' | '));
  close();
})();
