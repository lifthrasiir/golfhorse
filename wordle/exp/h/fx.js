// node fx.js state.json 'ie|a1e' ... : for each same-length formula pair, remap every z to the z' whose (I, a1) is closest
// to the old one, then coordinate descent on Z and lr (like ../g/lzt.js) with ../g/fr.js. Prints start / final cost.
process.env.WK = process.env.WK || 'fr.js';
const fs = require('fs'); const { run, end } = require(__dirname + '/../g/pool.js');
const st0 = JSON.parse(fs.readFileSync(process.argv[2]));
const BADZ = z => z < 0 || z > 126 || [34, 92, 10, 13].includes(z);
const F = e => new Function('z', 'return ' + e);
(async () => {
  for (const pair of process.argv.slice(3)) {
    const [ie, a1e] = pair.split('|'); const oI = F(st0.opt.ie || '2**(2-z%11)'), oA = F(st0.opt.a1e), nI = F(ie), nA = F(a1e);
    let st = { ...st0, opt: { ...st0.opt, ie, a1e } };
    st.Z = st0.Z.map(z => { let b = -1, bc = 1e9; for (let y = 0; y < 127; y++) if (!BADZ(y)) { const c = Math.abs(Math.log(nA(y) / oA(z))) + 3 * Math.abs(Math.log(nI(y) / oI(z))); if (c < bc) bc = c, b = y; } return b; });
    let [best] = await run([st]); const start = best;
    for (let pass = 0; pass < 12; pass++) { let any = false;
      for (let j = 0; j < st.Z.length; j++) { const zs = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 22].flatMap(d => [st.Z[j] + d, st.Z[j] - d]).filter(z => !BADZ(z));
        const r = await run(zs.map(z => ({ ...st, Z: st.Z.map((v, i) => i == j ? z : v) })));
        const bi = r.indexOf(Math.min(...r)); if (r[bi] < best - 1e-3) { best = r[bi]; st = { ...st, Z: st.Z.map((v, i) => i == j ? zs[bi] : v) }; any = true; } }
      const lrs = [-3, -2, -1, 1, 2, 3].map(d => st.lr + d); const r = await run(lrs.map(lr => ({ ...st, lr })));
      const bi = r.indexOf(Math.min(...r)); if (r[bi] < best - 1e-3) { best = r[bi]; st = { ...st, lr: lrs[bi] }; any = true; }
      if (!any) break; }
    console.log(pair, start.toFixed(2), best.toFixed(2)); fs.writeFileSync(process.env.OUT ? process.env.OUT + '/' + pair.replace(/[^0-9a-z.]/gi, '_') + '.json' : '/dev/null', JSON.stringify(st));
  }
  end();
})();
