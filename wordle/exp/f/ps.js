// permutation search of context order for a j-dependent init weight. node ps.js in.json out.json expr
const fs = require('fs'); const { run, end } = require('./pool.js');
let st = JSON.parse(fs.readFileSync(process.argv[2])); const out = process.argv[3]; st.opt = { ...(st.opt || {}), w0e: process.argv[4] };
const perm = (s, a, b) => { const f = [...s.feats], Z = [...s.Z]; [f[a], f[b]] = [f[b], f[a]]; [Z[a], Z[b]] = [Z[b], Z[a]]; return { ...s, feats: f, Z }; };
(async () => { let [best] = await run([st]); console.log('start', best.toFixed(2));
  // initial greedy: sort by trying each context in the top slot? just do swap passes
  for (let pass = 0; pass < 6; pass++) { let any = false; const n = st.feats.length; const c = [];
    for (let a = 0; a < n; a++) for (let b = a + 1; b < n; b++) c.push([a, b]);
    const r = await run(c.map(([a, b]) => perm(st, a, b)));
    const order = r.map((v, i) => [v, i]).sort((x, y) => x[0] - y[0]);
    // apply greedily non-conflicting improving swaps, then re-evaluate
    const used = new Set(); let cand = st;
    for (const [v, i] of order) { if (v > best - .05) break; const [a, b] = c[i]; if (used.has(a) || used.has(b)) continue; used.add(a); used.add(b); cand = perm(cand, a, b); }
    const [v] = await run([cand]);
    if (v < best - .01) { best = v; st = cand; any = true; } else if (order[0][0] < best - .01) { best = order[0][0]; st = perm(st, ...c[order[0][1]]); any = true; }
    fs.writeFileSync(out, JSON.stringify(st)); console.log('pass', pass, best.toFixed(2)); if (!any) break; }
  end(); })();
