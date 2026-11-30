// node sw.js state.json variants.js : variants.js exports (st) => [[name, partialState], ...]
const fs = require('fs'), path = require('path'); const { run, end } = require('./pool.js');
const st = JSON.parse(fs.readFileSync(process.argv[2])); const V = require(path.resolve(process.argv[3]))(st);
(async () => { const jobs = [['base', {}], ...V]; const r = await run(jobs.map(([, s]) => ({ ...st, ...s, opt: { ...(st.opt || {}), ...(s.opt || {}) } })));
  const b = r[0]; jobs.map((j, i) => [j[0], r[i]]).sort((a, b) => a[1] - b[1]).forEach(([n, v]) => console.log((v - b).toFixed(2).padStart(9), n)); end(); })();
