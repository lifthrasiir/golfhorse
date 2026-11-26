const fs = require('fs'); const { run, close } = require('./par.js')(9);
const F = JSON.parse(fs.readFileSync('g2.json')); const isn = F.map(f => f[1] == 'noc');
const J = [{}, { lrd: [800, 800, 800, 600, 800] }, { lrd: [800, 800, 800, 1000, 800] }, { lrd: [800, 800, 800, 800, 600] }, { lrd: [800, 800, 800, 800, 1000] }, { lrd: [800, 800, 500, 800, 800] },
  ...[.05, .1, .3, .5, 1].map(x => ({ prf: isn.map(n => n ? x : .2) })), { w0: .035 }, { w0: .045 }, { lr: 700 }, { lr: 900 }, { pri: .18 }, { pri: .22 }, { inc: 5.5 }, { inc: 6.5 }];
run(J.map(opts => ({ feats: F, opts }))).then(r => { J.forEach((o, i) => console.log(JSON.stringify(o).slice(0, 60), r[i].toFixed(1))); close(); });
