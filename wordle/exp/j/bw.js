// node bw.js wins.json dexpr outprefix [N]  -- exact builds of steering wins; keeps the smallest verified
const fs = require('fs'), cp = require('child_process');
const { mk2 } = require('../i/mk2.js'); const { build } = require('../../build/build.js');
const [wins, dexpr, out, N] = [JSON.parse(fs.readFileSync(process.argv[2])), process.argv[3], process.argv[4], +(process.argv[5] || 5)];
let best = null;
for (const w of wins.slice(0, N)) {
  let t = mk2({ ...w, ri1: true }); if (dexpr) t = t.replace("d||'q'", dexpr);
  const r = build(t, { Ts: [w.th] });
  console.log(r ? `total ${r.total} payload ${r.payload} code ${r.code} ideal ${r.ideal.toFixed(2)}` : 'fail', 'pred', w.total);
  if (r && (!best || r.total < best.total)) { best = r; fs.writeFileSync(out + '.js', r.prog); fs.writeFileSync(out + '.tmpl.js', t.replace(/R<\d+e\d+&&/, 'R<' + r.th.toExponential().replace('+', '') + '&&')); }
}
if (best) console.log('verify:', cp.execSync(`node ../../verifier.js ../../wordle.txt ${out}.js 2>&1`).toString().trim(), Buffer.byteLength(fs.readFileSync(out + '.js')));
