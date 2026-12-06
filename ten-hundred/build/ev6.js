// node build/ev6.js tmpl.js ['["from","to"]' ...]  -- quick score: code + quantised data + side (no encoding)
'use strict';
const fs = require('fs'); const b6 = require('./build6.js');
function score(t, o = {}) {
  const P = b6.parse(t), D = b6.dump(P), r = b6.optimizeLevels(P, D, o);
  const side = D.keys.length * Math.log(P.N) / Math.log(142), code = Buffer.byteLength(t.replace(/\n$/, '')) - 4;
  return { cont: r.cont, q: r.qc, nk: D.keys.length, side, code, tot: code + r.qc + side };
}
module.exports = { score };
if (require.main === module) {
  let t = fs.readFileSync(process.argv[2], 'utf8').replace(/\n$/, '');
  for (const a of process.argv.slice(3)) { const [x, y] = JSON.parse(a); if (!t.includes(x)) throw 'missing ' + x; t = t.split(x).join(y); }
  const s = score(t);
  console.log('cont', s.cont.toFixed(2), 'q', s.q.toFixed(2), 'nk', s.nk, 'side', s.side.toFixed(2), 'code', s.code, 'TOT', s.tot.toFixed(2));
}
