const fs = require('fs'); const { run, close } = require('./par.js')(9);
const F = JSON.parse(fs.readFileSync('g2.json'));
const J = [];
for (const c of [180, 200, 230, 260]) J.push({ lrd: [0, 1, 2, 3, 4].map(d => c * (d + 1)) });
for (const c of [250, 300, 350]) J.push({ lrd: [0, 1, 2, 3, 4].map(d => c * Math.max(d, .5)) });
J.push({ lrd: [800, 800, 600, 800, 1200] }, { lrd: [800, 800, 600, 800, 1500] }, { lrd: [800, 800, 600, 900, 1300] });
run(J.map(opts => ({ feats: F, opts }))).then(r => { J.forEach((o, i) => console.log(JSON.stringify(o), r[i].toFixed(1))); close(); });
