// node one.js state.json : cost of a state with the jo3 worker (env LR)
const { Worker } = require('worker_threads'); const st = JSON.parse(require('fs').readFileSync(process.argv[2]));
const w = new Worker(__dirname + '/jo3.js'); w.once('message', r => { console.log(process.env.LR, r.toFixed(2)); process.exit(0); }); w.postMessage({ feats: st.feats, Z: st.Z, Y: st.Y });
