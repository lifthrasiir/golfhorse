// Joint feature / parameter search. node jo.js design state.json [rounds]
// state = {feats:[spec], Z:[z]}; objective = data + T bytes + P bytes.
// env POOL: 'old' (cm 0/1, flags ''/q/k, p 0..2) or 'ext' (+ cm 2, flag pq, p 3); PRE: preset z list for the add scan
const fs = require('fs'); const { DES, mk, zb, BAD } = require('./q.js');
const [des, sf, rounds = 30] = process.argv.slice(2);
const zmax = DES[des][3];
const PRE = (process.env.PRE || '80,68,27,113').split(',').map(Number);
const ext = process.env.POOL == 'ext';
const sb = sp => { const [cm, fl, ps] = sp.split('/'); if (cm == 2 || fl == 'pq' || ps.includes('3')) return 2; return parseInt((cm == 1 ? '1' : '2') + ['', 'q', 'k'].indexOf(fl) + ps, 3) - 243 < 128 ? 1 : 2; };
const badspec = sp => { const [cm, fl, ps] = sp.split('/'); if (cm == 2 || fl == 'pq' || ps.includes('3')) return false; return [34, 92, 10, 13].includes(parseInt((cm == 1 ? '1' : '2') + ['', 'q', 'k'].indexOf(fl) + ps, 3) - 243); };
const SP = require('./spec.js');
const sbx = sp => ext ? SP.bytes(SP.code(sp)) : sb(sp), badx = sp => ext ? SP.bad(SP.code(sp)) : badspec(sp);
const pool = []; for (const cm of ext ? [0, 1, 2] : [0, 1]) for (const fl of ext ? ['', 'q', 'k', 'pq'] : ['', 'q', 'k']) for (let v = 0; v < (ext ? 256 : 81); v++) { const sp = cm + '/' + fl + '/' + v.toString(ext ? 4 : 3).padStart(4, '0'); if (!badx(sp)) pool.push(sp); }
if (process.env.POOLX) { // only the new kinds, without "equals c" positions: class of c, or the pq flag
  pool.length = 0;
  for (const cm of [0, 1, 2]) for (const fl of ['', 'q', 'k', 'pq']) if (cm == 2 || fl == 'pq') for (let v = 0; v < 81; v++) { const sp = cm + '/' + fl + '/' + v.toString(3).padStart(4, '0'); if (!badx(sp)) pool.push(sp); }
}
let st = JSON.parse(fs.readFileSync(sf));
const obj = (c, f, Z) => c + f.reduce((a, s) => a + sbx(s), 0) + Z.reduce((a, z) => a + zb(z), 0);
(async () => {
  const { run, close } = mk();
  const ev = async L => (await run(L.map(([feats, Z]) => ({ feats, Z, des })))).map((c, i) => obj(c, L[i][0], L[i][1]));
  let [best] = await ev([[st.feats, st.Z]]); console.log('start', best.toFixed(2), st.feats.length);
  const save = () => fs.writeFileSync(sf, JSON.stringify(st));
  const tune = async (full) => {
    for (;;) { const b0 = best;
      for (let j = 0; j < st.feats.length; j++) {
        let cand = []; if (full) for (let z = 0; z < zmax; z++) cand.push(z); else for (const m of [1, 2, 11, 22, 10, 12]) cand.push(st.Z[j] + m, st.Z[j] - m);
        cand = cand.filter(z => z >= 0 && z < zmax && !BAD(z) && z != st.Z[j]);
        const r = await ev(cand.map(z => [st.feats, st.Z.map((x, i) => i == j ? z : x)]));
        let bi = -1; r.forEach((v, i) => { if (v < best - 0.005) { best = v; bi = i; } }); if (bi >= 0) st.Z[j] = cand[bi];
      }
      save(); if (best > b0 - 0.2) break; }
    console.log(full ? 'tuneF' : 'tune', best.toFixed(2), JSON.stringify(st.Z));
  };
  for (let r = 0; r < +rounds; r++) {
    const b0 = best;
    // removals
    const rm = await ev(st.feats.map((_, i) => [st.feats.filter((_, j) => j != i), st.Z.filter((_, j) => j != i)]));
    let bi = rm.indexOf(Math.min(...rm));
    if (rm[bi] < best - 0.1) { console.log('rm', st.feats[bi], rm[bi].toFixed(2)); best = rm[bi]; st.feats.splice(bi, 1); st.Z.splice(bi, 1); save(); await tune(false); continue; }
    // additions: presets, then exhaustive z for the top few
    const cand = pool.filter(sp => !st.feats.includes(sp)); const jobs = [];
    for (const sp of cand) for (const z of PRE) jobs.push([sp, z]);
    const ar = await ev(jobs.map(([sp, z]) => [[...st.feats, sp], [...st.Z, z]]));
    const byspec = new Map(); ar.forEach((v, i) => { const sp = jobs[i][0]; if (!byspec.has(sp) || byspec.get(sp) > v) byspec.set(sp, v); });
    const top = [...byspec].sort((a, b) => a[1] - b[1]).slice(0, 8);
    console.log('add scan', top.slice(0, 5).map(([s, v]) => s + ' ' + v.toFixed(1)).join(' | '));
    const j2 = []; for (const [sp] of top) for (let z = 0; z < zmax; z++) if (!BAD(z)) j2.push([sp, z]);
    const r2 = await ev(j2.map(([sp, z]) => [[...st.feats, sp], [...st.Z, z]]));
    bi = r2.indexOf(Math.min(...r2));
    if (r2[bi] < best - 0.1) { console.log('add', j2[bi].join(' z='), r2[bi].toFixed(2)); best = r2[bi]; st.feats.push(j2[bi][0]); st.Z.push(j2[bi][1]); save(); await tune(false); }
    if (best > b0 - 0.1) break;
  }
  await tune(true);
  console.log('final', best.toFixed(2), JSON.stringify(st));
  close();
})();
