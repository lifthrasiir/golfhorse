// node hole.js tmpl.js out.js [NP] : for the `y+O` (holed) 3-byte mapping, try near-free perturbations of the
// template (mixer rate /N, init weight j/N) in parallel until build() finds an encoding; writes the smallest found
// among the first batch that succeeds. Variants are tried in order of distance from the original constants.
const fs = require('fs'), path = require('path'), { Worker, isMainThread, parentPort, workerData } = require('worker_threads');
if (!isMainThread) {
  const { build } = require('../../build/build.js');
  parentPort.on('message', src => { let r = null; try { r = build(src, process.env.R0ONLY ? { R0s: [+src.match(/R=i=(\d+)/)[1]] } : {}); } catch (e) { r = { err: String(e) }; } parentPort.postMessage(r && { prog: r.prog, total: r.total, ideal: r.ideal, th: r.th, r0: r.r0, err: r.err }); });
  return;
}
const src = fs.readFileSync(process.argv[2], 'utf8'), out = process.argv[3], NP = +(process.argv[4] || 8);
const lr = src.match(/\)\/(\d+),e\+=\+b/), w0 = src.match(/\|\|j\/(\d+)\)/);
const vars = [];
for (let d = 0; d <= 40; d++) for (const s of d ? [1, -1] : [1]) {
  if (lr) vars.push(src.replace(lr[0], lr[0].replace(lr[1], +lr[1] + s * d)));
  if (w0 && d) vars.push(src.replace(w0[0], w0[0].replace(w0[1], +w0[1] + s * d)));
}
let q = 0, best = null, done = 0, nok = 0; const MINOK = +(process.env.MINOK || 4); const ws = [];
const fin = () => { ws.forEach(w => w.terminate()); if (!best) { console.error('none'); process.exit(1); } fs.writeFileSync(out, best.prog); console.error('total', best.total, 'ideal', best.ideal.toFixed(1), 'th', best.th, 'R', best.r0); process.exit(0); };
for (let k = 0; k < NP; k++) { const w = new Worker(__filename); ws.push(w);
  const nx = () => { if (nok >= MINOK || q >= vars.length) { if (++done == NP) fin(); return; } const j = q++; w.once('message', r => { if (r && r.err) console.error('err', r.err); if (r && r.prog) { console.error('found at variant', j, r.total); nok++; if (!best || r.total < best.total) best = r; } nx(); }); w.postMessage(vars[j]); };
  nx(); }
