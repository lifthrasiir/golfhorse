// node build/lvsweep.js tmpl.js [repl...] -- sweep level grids hi-m/den for a template (data+side only)
'use strict';
const fs = require('fs'); const b6 = require('./build6.js');
let t = fs.readFileSync(process.argv[2], 'utf8').replace(/\n$/, '');
for (const a of process.argv.slice(3)) { const [x, y] = JSON.parse(a); if (!t.includes(x)) throw 'missing ' + x; t = t.split(x).join(y); }
const P = b6.parse(t), D = b6.dump(P); const w = b6.fitCont(D, P.bits, 400);
console.log('cont', b6.cost(D, P.bits, w).toFixed(2));
const res = [];
for (const hi of (process.env.HI || ".3,.4,.5,.6,.7,.8,.9,1,1.2,1.4").split(",").map(Number)) for (const den of (process.env.DEN || "2,2.5,3,4,5,6,7,8,9,10,12,14,16").split(",").map(Number)) {
  const L = [...Array(+(process.env.N || P.N))].map((_, m) => hi - m / den);
  if (L.some(x => !x)) continue;
  const q = Array.from(w, x => { let b = 0; for (let i = 1; i < L.length; i++) if (Math.abs(L[i] - x) < Math.abs(L[b] - x)) b = i; return b; });
  res.push([b6.quantCD(D, P.bits, L, q), hi, den]);
}
res.sort((a, b) => a[0] - b[0]); for (const r of res.slice(0, 8)) console.log(r[0].toFixed(2), r[1], r[2]);
