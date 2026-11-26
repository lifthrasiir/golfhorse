// Sibling-order steepest descent for a jo3 state (first six letters = vowel class). node ys3.js state.json
const { Worker } = require('worker_threads'); const fs = require('fs');
const sf = process.argv[2]; const st = JSON.parse(fs.readFileSync(sf));
const ws = [...Array(+(process.env.NW || 9))].map(() => new Worker(__dirname + '/jo3.js'));
const run = jobs => new Promise(res => { const out = []; let q = 0, done = 0; ws.forEach(w => { const nx = () => { if (q < jobs.length) { const j = q++; w.once('message', r => { out[j] = r; if (++done == jobs.length) res(out); else nx(); }); w.postMessage(jobs[j]); } }; nx(); }); });
(async () => {
  let Y = st.Y; let [best] = await run([{ feats: st.feats, Z: st.Z, Y }]); console.log('start', Y, best.toFixed(2));
  for (;;) {
    const C = new Set();
    for (let a = 0; a < 26; a++) for (let b = a + 1; b < 26; b++) if ((a < 6) == (b < 6)) { const y = [...Y];[y[a], y[b]] = [y[b], y[a]]; C.add(y.join('')); }
    for (let a = 6; a < 26; a++) for (let b = 6; b < 26; b++) if (Math.abs(a - b) > 1) { const y = [...Y]; const [ch] = y.splice(a, 1); y.splice(b, 0, ch); C.add(y.join('')); }
    const L = [...C]; const r = await run(L.map(Y => ({ feats: st.feats, Z: st.Z, Y })));
    const o = r.map((x, i) => [x, L[i]]).sort((a, b) => a[0] - b[0]);
    console.log('best', o[0][1], o[0][0].toFixed(2), '| next', o.slice(1, 4).map(x => x[0].toFixed(2)).join(' '));
    if (o[0][0] > best - 0.05) break; best = o[0][0]; Y = o[0][1];
    const s2 = JSON.parse(fs.readFileSync(sf)); s2.Y = Y; fs.writeFileSync(sf, JSON.stringify(s2));
  }
  console.log('final', Y, best.toFixed(2)); process.exit(0);
})();
