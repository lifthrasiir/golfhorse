// node build/search7.js tmpl.js out.js [seconds] [maxcost] [shard] [nshard]
// Encoding lottery: level-table perturbations enumerated in order of increasing model cost (best-first over
// combinations of single-key moves), every threshold tried for each; keeps the smallest verified program.
'use strict';
const fs = require('fs');
const b6 = require('./build6.js');
const [, , tf, outf, secs = '120', maxc = '0.6', shard = '0', nshard = '1'] = process.argv;
const tmpl = fs.readFileSync(tf, 'utf8');
const P = b6.parse(tmpl), D = b6.dump(P);
const opt = b6.optimizeLevels(P, D);
const { q: q0, fixed } = b6.fixHead(P, D, opt.q);
const L = P.levels, base = b6.cost(D, P.bits, q0.map(i => L[i]));
const T = b6.tailInfo(P);
const ths = []; for (let e = 5; e <= 6; e++) for (let m = 1; m <= 9; m++) ths.push(m + 'e' + e); ths.push('1e7');
const side = D.keys.length * Math.log(P.N) / Math.log(142);
console.error('est', base.toFixed(2), 'info', (base + side).toFixed(2), 'code', Buffer.byteLength(tmpl.replace(/\n$/, '')) - 4);
// single moves
const mv = [];
for (let k = 0; k < q0.length; k++) if (!fixed.has(k)) for (let ni = 0; ni < L.length; ni++) if (ni != q0[k]) {
  const qq = q0.slice(); qq[k] = ni; const c = b6.cost(D, P.bits, qq.map(i => L[i])) - base; if (c < +maxc) mv.push([c, k, ni]); }
mv.sort((a, b) => a[0] - b[0]);
console.error('moves', mv.length);
// enumerate combos (sets of moves on distinct keys) with additive cost < maxc, best-first
const combos = [[0, []]];
(function rec(start, cost, sel, keys) {
  for (let i = start; i < mv.length; i++) { const [c, k] = mv[i]; if (cost + c >= +maxc) break; if (keys.has(k)) continue;
    const s2 = sel.concat(i); combos.push([cost + c, s2]); if (combos.length > 2e5) return; keys.add(k); rec(i + 1, cost + c, s2, keys); keys.delete(k); }
})(0, 0, [], new Set());
combos.sort((a, b) => a[0] - b[0]);
console.error('combos', combos.length);
const t0 = Date.now(); let best = null, n = 0;
for (let ci = +shard; ci < combos.length; ci += +nshard) {
  if ((Date.now() - t0) / 1000 > +secs) break;
  const qq = q0.slice(); for (const i of combos[ci][1]) qq[mv[i][1]] = mv[i][2];
  n++;
  const s = b6.finish(P, D, qq, ths, { T, scoreOnly: 1 });
  if (s && (!best || s.n < best.n)) {
    const res = b6.makeProg(P, T, s); best = s;
    console.error('combo', ci, 'cost+', combos[ci][0].toFixed(3), 'payload', res.payload, 'total', res.bytes, 'th', s.th, 'tl', s.tl);
    fs.writeFileSync(outf, res.prog);
  }
}
console.error('done', n, 'tickets x', ths.length, 'best', best && best.n);
