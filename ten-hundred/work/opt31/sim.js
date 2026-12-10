// node work/opt31/sim.js model.js [codeBytes]
// Quick scorer for BFS-style templates. model.js is the template rewritten with two hooks:
//   LOG(base, key)  -- one mixer input: V*=(base)**weight[key]
//   BIT(D)          -- the decoded bit for decision D (oracle; uses globals $ and l)
// Prints cont / quantised (8 levels m/7-.5, CD + pairs) / side, in base-142 digits.
'use strict';
const fs = require('fs');
const b6 = require('../../build/build6.js');
const WORDS = b6.WORDS, SET = b6.SET, PRE = new Set();
for (const w of WORDS) for (let i = 0; i <= w.length; i++) PRE.add(w.slice(0, i));

function run(src, levels) {
  const ALPHA = src.match(/"(_[a-z]{26})"/)[1];
  const rows = [], keys = [], kid = new Map(), bits = [], out = [];
  let cur = [];
  const g = { $: '', l: 0 };
  const fn = new Function('LOG', 'BIT', 'console', 'G', 'var F,$,A,z,Q,l,c,b,m,V,y,S,T,P,Z,N=0;' + src);
  fn((base, key) => { key = key + ''; let id = kid.get(key); if (id === undefined) { kid.set(key, id = keys.length); keys.push(key); } cur.push(id, -Math.log(base)); return 1; },
    (D, $, l) => {
      let b;
      if (D >= 0) b = D ? PRE.has($ + ALPHA[D]) : SET.has($);
      else { b = false; for (let k = l + 1; k <= 26; k++) if (PRE.has($ + ALPHA[k])) { b = true; break; } }
      bits.push(+b); rows.push(cur); cur = []; return b;
    }, { log: s => out.push(s) }, g);
  if (out.length != WORDS.length || new Set(out).size != WORDS.length || !out.every(w => SET.has(w))) throw 'output mismatch ' + out.length;
  for (let n = 0; n < rows.length; n++) { const r = rows[n], m = new Map(); for (let i = 0; i < r.length; i += 2) m.set(r[i], (m.get(r[i]) || 0) + r[i + 1]); rows[n] = [].concat(...m); }
  const D = { rows, keys };
  const w = b6.fitCont(D, bits, 400);
  const cont = b6.cost(D, bits, w);
  const L = levels || [...Array(8)].map((_, m) => m / 7 - .5);
  const q = Array.from(w, x => { let b = 0; for (let i = 1; i < L.length; i++) if (Math.abs(L[i] - x) < Math.abs(L[b] - x)) b = i; return b; });
  const qc = b6.quantCD(D, bits, L, q, new Set(), true);
  const side = keys.length * Math.log(L.length) / Math.log(142);
  return { n: bits.length, cont, qc, nk: keys.length, side, w };
}
module.exports = { run };
if (require.main === module) {
  const src = fs.readFileSync(process.argv[2], 'utf8');
  const r = run(src);
  const code = +process.argv[3] || 0;
  console.log(`n ${r.n} cont ${r.cont.toFixed(2)} q ${r.qc.toFixed(2)} nk ${r.nk} side ${r.side.toFixed(2)} data ${(r.qc + r.side).toFixed(2)}` + (code ? ` TOT ${(code + r.qc + r.side).toFixed(2)}` : ''));
}
