const { T0 } = require('./bfs.js'); const { run, close } = require('./par.js')(9);
const vs = []; for (let v = 0; v < 243; v++) vs.push(v);
const jobs = vs.map(v => ({ d: v.toString(3).padStart(5, '0'), feats: [...T0, [v, 'noc']] }));
run(jobs).then(r => { const o = r.map((x, i) => [x, jobs[i].d]).sort((a, b) => a[0] - b[0]); console.log(o.slice(0, 15).map(x => x[1] + ' ' + x[0].toFixed(1)).join('\n')); close(); });
