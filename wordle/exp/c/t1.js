const { T0 } = require('./m.js'); const { run, close } = require('./par.js')(9);
const J = [{}, { sel: 'dk3' }, { sel: 'dkv' }, { sel: 'dkr' }, { sel: 'dkl' }, { sel: 'd' }];
run(J.map(opts => ({ feats: T0, opts }))).then(r => { J.forEach((o, i) => console.log(JSON.stringify(o), r[i].toFixed(1))); close(); });
