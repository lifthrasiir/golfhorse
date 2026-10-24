// Local search over the sibling alphabet order (first 6 = vowel class kept as a set). node ordsearch.js feats Y
const { Worker, isMainThread, parentPort, workerData } = require('worker_threads');
if (isMainThread) {
  const [feats, Y0] = process.argv.slice(2);
  const ws = Array.from({ length: 9 }, () => new Worker(__filename, { workerData: { feats } }));
  const evalAll = cands => new Promise(res => { const out = []; let q = 0; const nx = w => { if (q < cands.length) w.postMessage(cands[q++]) };
    ws.forEach(w => { w.removeAllListeners('message'); w.on('message', r => { out.push(r); if (out.length == cands.length) res(out); else nx(w) }); nx(w) }) });
  (async () => {
    let [best] = await evalAll([Y0]); console.log('start', best.bits.toFixed(1), best.Y);
    for (let it = 0; it < 6; it++) {
      const Y = best.Y, cands = [];
      for (let a = 0; a < 26; a++) for (let b = a + 1; b < 26; b++) { if ((a < 6) != (b < 6)) continue; const y = [...Y];[y[a], y[b]] = [y[b], y[a]]; cands.push(y.join('')); }
      // also moves: take letter a and insert at b (within the same class block)
      for (let a = 0; a < 26; a++) for (let b = 0; b < 26; b++) { if (a == b || Math.abs(a - b) == 1 || (a < 6) != (b < 6)) continue; const y = [...Y]; const [c] = y.splice(a, 1); y.splice(b, 0, c); cands.push(y.join('')); }
      const r = await evalAll([...new Set(cands)]); r.sort((x, y) => x.bits - y.bits);
      if (r[0].bits >= best.bits - 0.5) break; best = r[0]; console.log(it, best.bits.toFixed(1), best.Y);
    }
    console.log('final', best.Y); process.exit(0);
  })();
} else {
  const { decisions, column, cost } = require('./cm2.js'); const { F } = require('./pool.js'); const { setClasses } = require('./cm.js');
  setClasses('aeiouy');
  const names = workerData.feats.split(',');
  parentPort.on('message', Y => {
    const D = decisions([0, 1, 2, 3, 4], Y);
    const bits = cost(D, names.map(n => column(D, F[n])), column(D, st => st.d + '' + Math.min(st.k, 2)), { a: 1 / 7, a1: .24 / 7, lr: 1 / 800, w0: .04 }) / 7;
    parentPort.postMessage({ Y, bits });
  });
}
