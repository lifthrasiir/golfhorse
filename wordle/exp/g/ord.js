// node ord.js state.json : steepest descent over context-order swaps (the init weight j/N makes the order matter); saves the state on each improvement. env WK NW
const fs = require('fs'); const { run, end } = require('./pool.js');
const sf = process.argv[2]; let st = JSON.parse(fs.readFileSync(sf));
const sw = (s, a, b) => { const f = [...s.feats], Z = [...s.Z];[f[a], f[b]] = [f[b], f[a]];[Z[a], Z[b]] = [Z[b], Z[a]]; return { ...s, feats: f, Z }; };
(async () => {
  let [best] = await run([st]); console.log('start', best.toFixed(2));
  for (;;) { const C = []; const n = st.Z.length; for (let a = 0; a < n; a++) for (let b = a + 1; b < n; b++) C.push(sw(st, a, b));
    const r = await run(C); const bi = r.indexOf(Math.min(...r)); if (r[bi] > best - 0.01) break;
    best = r[bi]; st = C[bi]; fs.writeFileSync(sf, JSON.stringify(st)); console.log('swap', best.toFixed(2)); }
  console.log('final', best.toFixed(2)); end();
})();
