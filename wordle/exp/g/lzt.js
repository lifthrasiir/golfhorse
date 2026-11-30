// node lzt.js in.json out.json : local coordinate descent on Z (steps +-1,2,3,11,22) and lr, until no change. env WK NW
const fs = require('fs'); const { run, end } = require('./pool.js');
let st = JSON.parse(fs.readFileSync(process.argv[2])); const out = process.argv[3];
const BADZ = z => z < 0 || z > 126 || [34, 92, 10, 13].includes(z);
const job = s => ({ ...st, ...s });
(async () => {
  let [best] = await run([job({})]); console.log('start', best.toFixed(2));
  for (let pass = 0; pass < 20; pass++) { let any = false;
    for (let j = 0; j < st.Z.length; j++) { const zs = [1, 2, 3, 11, 22, 10, 12].flatMap(d => [st.Z[j] + d, st.Z[j] - d]).filter(z => !BADZ(z));
      const r = await run(zs.map(z => job({ Z: st.Z.map((v, i) => i == j ? z : v) })));
      const bi = r.indexOf(Math.min(...r)); if (r[bi] < best - 1e-3) { best = r[bi]; st.Z = st.Z.map((v, i) => i == j ? zs[bi] : v); any = true; fs.writeFileSync(out, JSON.stringify(st)); } }
    const lrs = [.9, .95, 1.05, 1.1].map(f => Math.round(st.lr * f)); const r = await run(lrs.map(lr => job({ lr })));
    const bi = r.indexOf(Math.min(...r)); if (r[bi] < best - 1e-3) { best = r[bi]; st.lr = lrs[bi]; any = true; fs.writeFileSync(out, JSON.stringify(st)); }
    console.log('pass', pass, best.toFixed(2)); if (!any) break; }
  console.log('final', best.toFixed(2)); end();
})();
