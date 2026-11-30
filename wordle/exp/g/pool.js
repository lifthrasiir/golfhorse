// shared worker pool: run(jobs) -> costs
const { Worker } = require('worker_threads');
const NW = +(process.env.NW || 10);
const ws = [...Array(NW)].map(() => new Worker(__dirname + '/' + (process.env.WK || 'r.js')));
const run = jobs => new Promise(res => { const out = []; let q = 0, done = 0; if (!jobs.length) return res(out);
  ws.forEach(w => { const nx = () => { if (q < jobs.length) { const j = q++; w.once('message', r => { out[j] = r; if (++done == jobs.length) res(out); else nx(); }); w.postMessage(jobs[j]); } }; nx(); }); });
module.exports = { run, end: () => ws.forEach(w => w.terminate()) };
