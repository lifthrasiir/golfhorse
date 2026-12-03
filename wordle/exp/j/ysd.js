// node ysd.js state.json out.json -- steepest-descent search of the sibling order Y (swaps + moves) with deep9e NOTUNE evals
// env passed through (FEAT, DMODE, EPS, LRA, LRB). Keeps the class = first 6 letters of Y.
const fs = require('fs'), { execFile } = require('child_process');
const [inp, out] = process.argv.slice(2); let st = JSON.parse(fs.readFileSync(inp));
const ev = Y => new Promise(res => execFile('wordle/exp/j/deep9e', [inp, '/dev/null', '8', '1', '0.9', '225', '0', '0', Y], { env: { ...process.env, NOTUNE: '1' } }, (e, so) => res(+so.match(/data=([\d.]+)/)[1])));
async function pmap(xs, f, n = 10) { const r = []; let i = 0; await Promise.all(Array.from({ length: n }, async () => { while (i < xs.length) { const k = i++; r[k] = await f(xs[k]); } })); return r; }
(async () => {
  let Y = st.Y, cur = await ev(Y); console.log('start', cur, Y);
  for (let step = 0; step < 30; step++) {
    const c = new Set();
    for (let a = 0; a < 26; a++) for (let b = a + 1; b < 26; b++) { const y = [...Y]; [y[a], y[b]] = [y[b], y[a]]; c.add(y.join('')); }
    for (let a = 0; a < 26; a++) for (let b = 0; b < 26; b++) if (a != b) { const y = [...Y]; const [ch] = y.splice(a, 1); y.splice(b, 0, ch); c.add(y.join('')); }
    c.delete(Y); const cs = [...c]; const sc = await pmap(cs, ev);
    let bi = 0; sc.forEach((v, i) => { if (v < sc[bi]) bi = i; });
    if (sc[bi] < cur - 0.03) { cur = sc[bi]; Y = cs[bi]; console.log('step', step, cur, Y); st.Y = Y; fs.writeFileSync(out, JSON.stringify(st, null, 1)); } else { console.log('converged', cur); break; }
  }
})();
