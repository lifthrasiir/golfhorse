// Greedy forward selection of features.  node greedy.js P A sel [start feats,comma] [steps] [filter regex]
const { Worker, isMainThread, parentPort, workerData } = require('worker_threads');
const { decisions, column, cost } = require('./cm2.js');
const { F, S } = require('./pool.js');

if (isMainThread) {
  const [P, A, selN, start = '', steps = 20, filt = '.', opt = '{}', pen = 0] = process.argv.slice(2);
  const names = Object.keys(F).filter(n => new RegExp(filt).test(n));
  const NW = 9;
  const ws = Array.from({ length: NW }, () => new Worker(__filename, { workerData: { P, A, selN, opt } }));
  const evalAll = cands => new Promise(res => {
    const out = []; let q = 0, done = 0;
    const next = w => { if (q < cands.length) { const c = cands[q++]; w.postMessage(c); } };
    ws.forEach(w => { w.removeAllListeners('message'); w.on('message', r => { out.push(r); done++; if (done === cands.length) res(out); else next(w); }); next(w); });
  });
  (async () => {
    let cur = start ? start.split(',') : [];
    let [best] = await evalAll([cur]);
    console.log('start', (best.bits / 7).toFixed(1), cur.join(','));
    for (let s = 0; s < +steps; s++) {
      const cands = names.filter(n => !cur.includes(n)).map(n => [...cur, n]);
      const r = await evalAll(cands);
      r.sort((a, b) => a.bits - b.bits);
      if (r[0].bits >= best.bits - 8 * 7 * +pen) break;
      best = r[0]; cur = best.f;
      console.log(s, (best.bits / 7).toFixed(1), cur.at(-1), '|', r.slice(1, 4).map(x => x.f.at(-1) + ':' + (x.bits / 7).toFixed(0)).join(' '));
    }
    console.log('final', cur.join(','));
    process.exit(0);
  })();
} else {
  const { P, A, selN, opt } = workerData; const O = JSON.parse(opt); if (O.cls) require('./cm.js').setClasses(O.cls);
  const D = (A[0]=='U'?require('./cm.js').decisionsU:decisions)([...P].map(Number), A.replace('U',''));
  const cache = {};
  const col = n => cache[n] || (cache[n] = column(D, F[n]));
  const sel = column(D, S[selN]);
  parentPort.on('message', f => parentPort.postMessage({ f, bits: cost(D, f.map(col), sel, O) }));
}
