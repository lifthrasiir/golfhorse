// one-feature additions: every aux token x a subset of v, with/without c
const { T0 } = require('./m.js'); const { run, close } = require('./par.js')(9);
const toks = (process.argv[2] || 'eq,eqa,eql,eqn,dbl,q2,q1,L0,L1,Lr,Lm,Lc,L0v,pk,pk3,pq,anc,ank,psc,psn,vc,d,cv,q+k').split(',');
const vs = [0, 1, 2, 5, 8, 26, 44, 53, 80, 74, 77, 79, 78, 71, 62, 161, 242, 107, 134, 81, 162];
(async () => {
  const [base] = await run([{ feats: T0 }]);
  for (const t of toks) {
    const jobs = [];
    for (const v of vs) for (const a of [t, t + '+noc']) jobs.push({ f: [v, a], feats: [...T0, [v, a]] });
    const r = await run(jobs);
    const o = r.map((x, i) => [x - base, jobs[i].f]).sort((a, b) => a[0] - b[0]);
    console.log(t.padEnd(8), o.slice(0, 6).map(([x, f]) => f[0].toString(3).padStart(5, '0') + (f[1].includes('noc') ? 'n' : '') + ' ' + x.toFixed(1)).join(' | '));
  }
  close();
})();
