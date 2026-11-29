// node one.js state.json [worker=../e/w.js] : one evaluation
const { Worker } = require('worker_threads'); const fs = require('fs');
const st = JSON.parse(fs.readFileSync(process.argv[2])); const w = new Worker(require('path').resolve(process.argv[3] || '../e/w.js'));
const t0 = Date.now(); w.on('message', r => { console.log(r, (Date.now() - t0) + 'ms'); process.exit(0); }); w.postMessage(st);
