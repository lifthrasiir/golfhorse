// FEAT5=1 LRM=1 node bw9.js wins.json outprefix [N] -- exact builds of steering wins, keeps the smallest verified
const fs = require('fs'), cp = require('child_process'); const { mk9 } = require('./mk9.js'); const { build } = require('../../build/build.js');
const [wins, out, N] = [JSON.parse(fs.readFileSync(process.argv[2])), process.argv[3], +(process.argv[4] || 5)];
const o = { feat5: !!process.env.FEAT5, lrm: +process.env.LRM || 0, feat6: !!process.env.FEAT6 };
let best = null;
for (const w of wins.slice(0, N)) {
  const t = mk9({ ...w, ri1: true }, o); const r = build(t, { Ts: [w.th] });
  console.log(r ? `total ${r.total} payload ${r.payload} code ${r.code} ideal ${r.ideal.toFixed(2)}` : 'fail', 'pred', w.total);
  if (r && (!best || r.total < best.total)) { best = r; fs.writeFileSync(out + '.js', r.prog); fs.writeFileSync(out + '.tmpl.js', t.replace(/R<\d+e\d+&&/, 'R<' + r.th.toExponential().replace('+', '') + '&&')); fs.writeFileSync(out + '.st.json', JSON.stringify({ ...w, ...o })); }
}
if (best) console.log('verify:', cp.execSync(`node ../../verifier.js ../../wordle.txt ${out}.js 2>&1`).toString().trim(), Buffer.byteLength(fs.readFileSync(out + '.js')));
