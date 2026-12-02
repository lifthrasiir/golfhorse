// node sens.js state.json out.json : v (code value, R=1) and cost of every single z step and context swap
process.env.WK = 'fr.js'; process.env.NW = process.env.NW || 4;
const fs = require('fs'); const { run, end } = require(__dirname + '/../g/pool.js'); const { tv } = require('./tv.js'); const { mk } = require(__dirname + '/../g/mkg.js');
const st = JSON.parse(fs.readFileSync(process.argv[2])); const C = [{ m: 'base', s: st }];
const BADZ = z => z < 0 || z > 126 || [34, 92, 10, 13].includes(z);
for (let j = 0; j < st.Z.length; j++) for (const d of [-1, 1, -2, 2]) { const Z = [...st.Z]; Z[j] += d; if (!BADZ(Z[j])) C.push({ m: 'z' + j + (d > 0 ? '+' : '') + d, s: { ...st, Z } }); }
for (let a = 0; a < st.Z.length; a++) for (let b = a + 1; b < st.Z.length; b++) { const f = [...st.feats], Z = [...st.Z];[f[a], f[b]] = [f[b], f[a]];[Z[a], Z[b]] = [Z[b], Z[a]]; C.push({ m: 's' + a + ',' + b, s: { ...st, feats: f, Z } }); }
run(C.map(c => c.s)).then(r => { const o = C.map((c, i) => ({ m: c.m, cost: r[i], v: tv(mk(c.s)), s: c.s })); fs.writeFileSync(process.argv[3], JSON.stringify(o)); end(); });
