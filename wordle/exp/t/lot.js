// node lot.js tmpl.js out_prefix : trace once, then try every |K rounding (0..9) x many thresholds; keep the shortest encoding
const fs = require('fs'), lib = require('../../build/lib.js');
const tr0 = lib.trace; let cache = null, OR = 0;
lib.trace = src => ({ ...(cache || (cache = tr0(src))), OR });
const { build } = require('../../build/build.js');
let tm = fs.readFileSync(process.argv[2], 'utf8');
const Ts = []; for (const e of [5, 6]) for (let m = 1; m <= 9; m++) Ts.push(m * 10 ** e); Ts.push(1e7);
let best = null; const ORs = (process.env.ORS || '0,1,2,3,4,5,6,7,8,9').split(',').map(Number);
for (OR of ORs) for (const th of Ts) {
  const t = tm.replace(/R\/\+\+t\|\d/, 'R/++t|' + OR).replace(/R<(\d+e\d+|\d+)&&/, 'R<' + th.toExponential().replace('+', '') + '&&');
  const r = build(t, { Ts: [th] });
  if (!r) continue;
  console.log('OK OR', OR, 'th', th, 'total', r.total, 'payload', r.payload, 'ideal', r.ideal.toFixed(2), r.n.join('/'));
  if (!best || r.total < best.total) { best = r; fs.writeFileSync(process.argv[3] + '.js', r.bytes); fs.writeFileSync(process.argv[3] + '.tmpl.js', t); }
}
console.log('best', best && best.total);
