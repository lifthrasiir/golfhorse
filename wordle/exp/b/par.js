// parallel evaluation of feature sets: run(jobs) where job = {feats, opts}
const { Worker, isMainThread, parentPort } = require('worker_threads');
if (isMainThread) {
  module.exports = (NW = +(process.env.NW || 8)) => {
    const ws = [...Array(NW)].map(() => new Worker(__filename));
    const run = jobs => new Promise(res => {
      const out = []; let q = 0, done = 0;
      if (!jobs.length) return res(out);
      ws.forEach(w => { const nx = () => { if (q < jobs.length) { const j = q++; w.once('message', r => { out[j] = r; if (++done == jobs.length) res(out); else nx(); }); w.postMessage(jobs[j]); } }; nx(); });
    });
    return { run, close: () => ws.forEach(w => w.terminate()) };
  };
} else {
  const { cost } = require(process.env.MODEL || './bfs.js');
  parentPort.on('message', j => parentPort.postMessage(cost(j.feats, j.opts)));
}
