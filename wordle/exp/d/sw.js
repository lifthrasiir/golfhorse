// node sw.js jobs.js : runs each job {name, o} in parallel workers; o.sel given as a string
const { Worker, isMainThread, parentPort, workerData } = require('worker_threads');
if (!isMainThread) {
  const { cost, st0, V, Y } = require('./r.js');
  parentPort.on('message', j => { const o = { ...j.o }; if (o.sel) o.sel = eval(o.sel); const st = j.st || st0; parentPort.postMessage(j.name + ' ' + cost(st, o).toFixed(2)); });
} else {
  const jobs = require(require('path').resolve(process.argv[2]));
  const NW = Math.min(9, jobs.length); let q = 0;
  for (let w = 0; w < NW; w++) { const wk = new Worker(__filename); const nx = () => { if (q < jobs.length) wk.postMessage(jobs[q++]); else wk.terminate(); }; wk.on('message', m => { console.log(m); nx(); }); nx(); }
}
