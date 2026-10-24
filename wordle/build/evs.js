// node evs.js tmpl.js variants.js : scores string-replacement variants of a template by estimated total size
// (ideal payload bytes at log2(B) bits/byte + code). variants.js exports [[name, [[from,to],...] | template], ...]
const { Worker, isMainThread, parentPort, workerData } = require('worker_threads');
const fs = require('fs'), path = require('path');
if (isMainThread) {
  const tmpl = fs.readFileSync(process.argv[2], 'utf8');
  const V = require(path.resolve(process.argv[3]));
  const jobs = [['base', []], ...V];
  const res = []; let q = 0;
  const NW = Math.min(+(process.env.NW || 9), jobs.length);
  for (let w = 0; w < NW; w++) {
    const wk = new Worker(__filename, { workerData: { tmpl } });
    const nx = () => { if (q < jobs.length) wk.postMessage(jobs[q++]); else wk.terminate(); };
    wk.on('message', r => { res.push(r); console.log(r.name.padEnd(30), r.err || r.total.toFixed(1) + '  (code ' + r.code + ', data ' + r.data.toFixed(1) + ')'); nx(); });
    nx();
  }
} else {
  const { trace } = require('./lib.js');
  parentPort.on('message', ([name, reps]) => {
    let t = workerData.tmpl, err = '';
    if (typeof reps == 'string') t = reps; // a whole template
    else for (const [a, b] of reps) { if (!t.includes(a)) err = 'missing ' + a; t = t.split(a).join(b); }
    if (err) return parentPort.postMessage({ name, err });
    try { const r = trace(t); const data = r.ideal / Math.log2(r.B); parentPort.postMessage({ name, total: data + r.code, code: r.code, data }); }
    catch (e) { parentPort.postMessage({ name, err: String(e).slice(0, 80) }); }
  });
}
