const cfg = require('./c5.js'); const { D } = require('./h1.js');
const S = new Set(); cfg.ctxs.forEach((f, i) => { for (const d of D) S.add(i + f(d)); });
console.log('distinct', S.size, 'contexts', cfg.ctxs.length);
