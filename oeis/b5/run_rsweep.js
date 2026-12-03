const fs = require('fs'), cp = require('child_process');
const { Worker, isMainThread, parentPort, workerData } = require('worker_threads');
const path = require('path');
const O = process.cwd();

if (!isMainThread) {
  const { trace } = require(path.join(O, 'build/lib3.js'));
  const T = fs.readFileSync(workerData, 'utf8');
  parentPort.on('message', ({ id, src }) => {
    let c;
    try { c = trace(T, src).ideal / Math.log2(141); } catch (e) { c = 1e9; }
    parentPort.postMessage({ id, c });
  });
  return;
}

const pf = 'src/prog.js', tf = 'entry.tmpl.js', outf = 'src/prog.js';
let P = fs.readFileSync(pf, 'utf8');
const NW = 8;
const W = [...Array(NW)].map(() => new Worker(__filename, { workerData: tf }));
let id = 0; const pend = {};
W.forEach(w => w.on('message', m => { pend[m.id](m.c); delete pend[m.id]; }));
let rr = 0;
const cost = src => new Promise(r => { const i = id++; pend[i] = r; W[rr++ % NW].postMessage({ id: i, src }); });
const ok = s => {
  fs.writeFileSync('/tmp/rs_chk.js', s);
  try {
    const o = cp.execSync('node exp/check.js /tmp/rs_chk.js', { cwd: O, stdio: 'pipe' }).toString();
    return /ok 176\/176/.test(o) && !/COMPAT/.test(o);
  } catch (e) { return false; }
};

const lets = 'nkdxijmtsvqeaflrcbuo';
(async () => {
  const L = P.split('\n');
  const ci = L.findIndex(l => l.startsWith('console.log(`'));
  const base = await cost(P);
  console.log('base', base.toFixed(2), 'code lines:', ci);

  const V = [];
  for (let i = 0; i < ci; i++) {
    const l = L[i];
    if (P.split(l).length !== 2) continue;
    const body = l.replace(/\d+n/g, '');
    const ids = new Set((body.match(/(?<![\w.$])[a-z](?![\w$])/g) || []));
    for (const x of ids) {
      for (const y of lets) {
        if (ids.has(y)) continue;
        const re = new RegExp('(?<![\\w.$])' + x + '(?![\\w$])', 'g');
        V.push([i + ':' + x + '>' + y, l, l.replace(re, y)]);
      }
    }
  }
  // Also include the g3 decoder line!
  const g3Idx = L.findIndex(l => l.includes('**4n*'));
  if (g3Idx >= 0) {
    const l = L[g3Idx];
    const body = l.replace(/\d+n/g, '');
    const ids = new Set((body.match(/(?<![\w.$])[a-z](?![\w$])/g) || []));
    for (const x of ids) {
      for (const y of lets) {
        if (ids.has(y)) continue;
        const re = new RegExp('(?<![\\w.$])' + x + '(?![\\w$])', 'g');
        V.push([g3Idx + ':' + x + '>' + y, l, l.replace(re, y)]);
      }
    }
  }

  console.log('variants', V.length);
  const cs = await Promise.all(V.map(([lab, a, b]) => cost(P.replace(a, () => b)).then(c => [c - base, lab, a, b])));
  cs.sort((a, b) => a[0] - b[0]);
  const good = cs.filter(x => x[0] < -0.05);
  console.log('candidates', good.length);
  let best = base;
  for (const [d, lab, a, b] of good) {
    if (P.split(a).length !== 2) continue;
    const q = P.replace(a, () => b);
    const c = await cost(q);
    if (c < best - 0.05 && ok(q)) {
      best = c; P = q;
      console.log('accept', lab, d.toFixed(2), 'cum:', (best - base).toFixed(2), 'now:', best.toFixed(2));
      fs.writeFileSync(outf, P);
    }
  }
  console.log('total saved:', (best - base).toFixed(2), 'final:', best.toFixed(2));
  process.exit(0);
})();
