// node build/evb6.js tmpl.js variants.txt [shard nshard] -- each line: JSON array of [from,to] pairs; prints TOT delta vs base
'use strict';
const fs = require('fs'); const { score } = require('./ev6.js');
const base = fs.readFileSync(process.argv[2], 'utf8').replace(/\n$/, '');
const lines = fs.readFileSync(process.argv[3], 'utf8').split('\n').filter(l => l.trim() && !l.startsWith('#'));
const sh = +(process.argv[4] || 0), ns = +(process.argv[5] || 1);
const b = process.env.NOBASE ? null : score(base);
if (b && sh == 0) console.log('BASE TOT', b.tot.toFixed(2), 'q', b.q.toFixed(2), 'nk', b.nk, 'code', b.code);
lines.forEach((l, idx) => {
  if (idx % ns != sh) return;
  let t = base; const reps = JSON.parse(l);
  try { for (const [x, y] of reps) { if (!t.includes(x)) throw 'missing ' + x; t = t.split(x).join(y); }
    const s = score(t);
    console.log((b ? (s.tot - b.tot).toFixed(2) : '') + '\tTOT ' + s.tot.toFixed(2) + ' q ' + s.q.toFixed(2) + ' cont ' + s.cont.toFixed(2) + ' nk ' + s.nk + ' code ' + s.code + '\t' + l);
  } catch (e) { console.log('ERR\t' + e + '\t' + l); }
});
