// greedy add/remove of features on a real template; node fgreedy.js tmpl rounds
const { Worker, isMainThread, parentPort, workerData } = require('worker_threads');
const fs = require('fs');
if (isMainThread) {
  const tmpl0 = fs.readFileSync(process.argv[2], 'utf8');
  const m = tmpl0.match(/T=\[\.\.\."([^"]*)"\]/);
  let cur = [...m[1]].map(c => c.charCodeAt());
  const mk = fs2 => tmpl0.replace(m[0], () => 'T=[..."' + fs2.map(v => String.fromCharCode(v)).join('') + '"]');
  const bad = v => [34, 92, 10, 13].includes(v);
  const NW = +(process.env.NW || 2);
  const ws = [...Array(NW)].map(() => new Worker(__filename));
  const run = jobs => new Promise(res => {
    const out = []; let q = 0, done = 0;
    if (!jobs.length) return res(out);
    ws.forEach(w => {
      const nx = () => { if (q < jobs.length) { const j = q++; w.once('message', r => { out[j] = r; done++; if (done == jobs.length) res(out); else nx(); }); w.postMessage(jobs[j].t); } };
      nx();
    });
  });
  (async () => {
    let [base] = await run([{ t: mk(cur) }]);
    console.log('start', base.toFixed(1), cur.length);
    for (let round = 0; round < +(process.argv[3] || 10); round++) {
      const jobs = [];
      for (let i = 0; i < cur.length; i++) jobs.push({ d: 'rm ' + cur[i].toString(3), f: cur.filter((_, j) => j != i) });
      for (let v = 0; v < 243; v++) if (!cur.includes(v) && !bad(v)) jobs.push({ d: 'add ' + v.toString(3), f: [...cur, v] });
      jobs.forEach(j => j.t = mk(j.f));
      const r = await run(jobs);
      let bi = -1; r.forEach((x, i) => { if (bi < 0 || x < r[bi]) bi = i; });
      const top = r.map((x, i) => [x, jobs[i].d]).sort((a, b) => a[0] - b[0]).slice(0, 6);
      console.log('round', round, 'best', top.map(([x, d]) => d + ' ' + x.toFixed(1)).join(' | '));
      if (r[bi] >= base - 0.3) break;
      base = r[bi]; cur = jobs[bi].f;
      console.log('accept', jobs[bi].d, base.toFixed(1), JSON.stringify(String.fromCharCode(...cur)));
      fs.writeFileSync(process.argv[2] + '.greedy', mk(cur));
    }
    ws.forEach(w => w.terminate());
  })();
} else {
  const { trace } = require(__dirname+'/../../build/lib.js');
  parentPort.on('message', t => { try { const r = trace(t); parentPort.postMessage(r.ideal / Math.log2(r.B) + r.code); } catch (e) { parentPort.postMessage(1e9); } });
}
