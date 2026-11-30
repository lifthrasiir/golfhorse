// node ordc.js in.json out.json [T0MIN] : swap contexts (with their z) until the first decision's t0 = prod (.2/a1)^(j/W) >= T0MIN
// (then p(1) < 1/3 at the first decision, so `R=i=3` decodes), choosing the cheapest swaps. env WK NW
const fs = require('fs'); const { run, end } = require('./pool.js');
let st = JSON.parse(fs.readFileSync(process.argv[2])); const out = process.argv[3], TMIN = +(process.argv[4] || 2.05);
const a1 = new Function('z', 'return ' + (st.opt.a1e || '3**(5-z/11)')), W = +st.opt.w0e.match(/^j\/(\d+)$/)[1];
const lt = Z => Z.reduce((a, z, j) => a + j / W * Math.log(.2 / a1(z)), 0);
const sw = (s, a, b) => { const f = [...s.feats], Z = [...s.Z];[f[a], f[b]] = [f[b], f[a]];[Z[a], Z[b]] = [Z[b], Z[a]]; return { ...s, feats: f, Z }; };
(async () => {
  let [best] = await run([st]); console.log('start', best.toFixed(2), 't0', Math.exp(lt(st.Z)).toFixed(3));
  while (lt(st.Z) < Math.log(TMIN)) { const C = []; const n = st.Z.length;
    for (let a = 0; a < n; a++) for (let b = a + 1; b < n; b++) { const s = sw(st, a, b); if (lt(s.Z) > lt(st.Z)) C.push(s); }
    const r = await run(C); const L0 = lt(st.Z);
    const feas = C.map((s, i) => [r[i], s]).filter(([, s]) => lt(s.Z) >= Math.log(TMIN)).sort((x, y) => x[0] - y[0]);
    if (feas.length) { [best, st] = feas[0]; break; }
    const eff = C.map((s, i) => [(r[i] - best) / (lt(s.Z) - L0), r[i], s]).sort((x, y) => x[0] - y[0]); [, best, st] = eff[0];
    console.log('step', best.toFixed(2), 't0', Math.exp(lt(st.Z)).toFixed(3)); }
  console.log('final', best.toFixed(2), 't0', Math.exp(lt(st.Z)).toFixed(3)); fs.writeFileSync(out, JSON.stringify(st)); end();
})();
