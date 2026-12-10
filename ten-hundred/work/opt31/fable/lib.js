// generic recorder/scorer. rec.log(base,key): mixer input V*=base**w[key]; rec.bit(b,tag): close decision.
'use strict';
const b6 = require('../../../build/build6.js');
const WORDS = process.env.REV ? b6.WORDS.map(w => [...w].reverse().join('')) : b6.WORDS, SET = new Set(WORDS), PRE = new Set(), CNT = new Map();
for (const w of WORDS) for (let i = 0; i <= w.length; i++) { const p = w.slice(0, i); PRE.add(p); CNT.set(p, (CNT.get(p) || 0) + 1); }
function Rec() {
  const rows = [], keys = [], kid = new Map(), bits = [], tags = []; let cur = [];
  return {
    log(base, key) { key = key + ''; let id = kid.get(key); if (id === undefined) { kid.set(key, id = keys.length); keys.push(key); } cur.push(id, -Math.log(base)); return 1; },
    bit(b, tag) { bits.push(+b); tags.push(tag); const m = new Map(); for (let i = 0; i < cur.length; i += 2) m.set(cur[i], (m.get(cur[i]) || 0) + cur[i + 1]); rows.push([].concat(...m)); cur = []; return b; },
    score(code, opt = {}) {
      const D = { rows, keys }, nl = opt.levels || 8;
      const w = b6.fitCont(D, bits, opt.iters || 400), cont = b6.cost(D, bits, w);
      const L = [...Array(nl)].map((_, m) => m / (nl - 1) - .5);
      const q = Array.from(w, x => { let b = 0; for (let i = 1; i < L.length; i++) if (Math.abs(L[i] - x) < Math.abs(L[b] - x)) b = i; return b; });
      const qc = opt.noq ? cont : b6.quantCD(D, bits, L, q, new Set(), true);
      const side = keys.length * Math.log(nl) / Math.log(142);
      const res = { n: bits.length, cont, qc, nk: keys.length, side, tot: code + qc + side, w, q, L, keys };
      if (opt.brk) { const by = {}; for (let n = 0; n < rows.length; n++) { const r = rows[n]; let z = 0; for (let i = 0; i < r.length; i += 2) z += L[q[r[i]]] * r[i + 1]; const c = (bits[n] ? Math.log1p(Math.exp(-z)) : Math.log1p(Math.exp(z))) / Math.log(142); const t = by[tags[n]] = by[tags[n]] || [0, 0]; t[0]++; t[1] += c; } res.by = by; }
      return res;
    }, rows, bits, keys
  };
}
const fmt = (name, r) => `${name}: n ${r.n} cont ${r.cont.toFixed(2)} q ${r.qc.toFixed(2)} nk ${r.nk} side ${r.side.toFixed(2)} TOT ${r.tot.toFixed(2)}`;
module.exports = { Rec, WORDS, SET, PRE, CNT, fmt };
