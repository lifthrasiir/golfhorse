const { T0 } = require('./bfs.js'); const { run, close } = require('./par.js')(2);
const J = [{}, { prid: [.2, .2, .2, .2, .3] }, { prid: [.2, .2, .2, .2, .15] }, { prid: [.2, .2, .2, .3, .2] }, { prid: [.2, .2, .2, .15, .2] }, { prid: [.2, .2, .3, .2, .2] },
  { anneal: [2, 1000, .5] }, { anneal: [1.5, 3000, .3] }, { anneal: [3, 300, .5] }, { incd: [6, 6, 6, 6, 5] }, { incd: [6, 6, 6, 6, 7] }, { incd: [6, 6, 6, 5, 6] }, { incd: [6, 6, 6, 7, 6] }];
run(J.map(opts => ({ feats: T0, opts }))).then(r => { J.forEach((o, i) => console.log(JSON.stringify(o), r[i].toFixed(1))); close(); });
