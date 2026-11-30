// node ys.js state.json : sibling-order steepest descent (swaps within the vowel class / within the rest, and moves of consonants); saves on improvement. env WK NW
const fs = require('fs'); const { run, end } = require('./pool.js');
const sf = process.argv[2]; let st = JSON.parse(fs.readFileSync(sf));
(async () => {
  let [best] = await run([st]); console.log('start', st.Y, best.toFixed(2));
  for (;;) { const C = new Set(), Y = st.Y;
    for (let a = 0; a < 26; a++) for (let b = a + 1; b < 26; b++) if ((a < 6) == (b < 6)) { const y = [...Y];[y[a], y[b]] = [y[b], y[a]]; C.add(y.join('')); }
    for (let a = 6; a < 26; a++) for (let b = 6; b < 26; b++) if (Math.abs(a - b) > 1) { const y = [...Y]; const [ch] = y.splice(a, 1); y.splice(b, 0, ch); C.add(y.join('')); }
    const L = [...C]; const r = await run(L.map(Y => ({ ...st, Y })));
    const bi = r.indexOf(Math.min(...r)); if (r[bi] > best - 0.01) break;
    best = r[bi]; st = { ...st, Y: L[bi] }; fs.writeFileSync(sf, JSON.stringify(st)); console.log('Y', st.Y, best.toFixed(2)); }
  console.log('final', best.toFixed(2)); end();
})();
