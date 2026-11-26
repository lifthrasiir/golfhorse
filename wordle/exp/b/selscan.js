const { T0 } = require('./bfs.js'); const { run, close } = require('./par.js')(2);
const S = ['dk', 'dkv', 'dc', 'dkc', 'dk3', 'dkb', 'd'];
run(S.map(sel => ({ feats: T0, opts: { sel } }))).then(r => { S.forEach((s, i) => console.log(s, r[i].toFixed(1))); close(); });
