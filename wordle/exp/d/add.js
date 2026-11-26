// add-scan: node add.js spec1 spec2 ... ; each spec tried with all z, on the current state; prints best delta (data + T bytes~1 + P 1)
const { Worker, isMainThread, parentPort } = require('worker_threads');
if (!isMainThread) {
  const m = require('../c/m.js'); const { AUX, W } = m;
  const pre = [0, 1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n))));
  const Y = require('./r.js').Y;
  const nch = new Map(); for (let n = 1; n <= 5; n++) for (const p of pre[n]) { const u = p.slice(0, -1); nch.set(u, (nch.get(u) || 0) + 1); }
  const kids = new Map(); for (let n = 1; n <= 5; n++) for (const p of pre[n]) { const u = p.slice(0, -1); if (!kids.has(u)) kids.set(u, []); kids.get(u).push(p.slice(-1)); }
  for (const v of kids.values()) v.sort((a, b) => Y.indexOf(a) - Y.indexOf(b));
  AUX.pn = ({ s }) => s.length ? nch.get(s.slice(0, -1)) : -1;
  AUX.pn3 = ({ s }) => s.length ? Math.min(nch.get(s.slice(0, -1)), 3) : -1;
  AUX.pr = ({ s }) => s.length ? nch.get(s.slice(0, -1)) - kids.get(s.slice(0, -1)).indexOf(s.slice(-1)) : -1; // remaining siblings incl. self
  AUX.nx = ({ s }) => { if (!s.length) return '-'; const a = kids.get(s.slice(0, -1)); return a[a.indexOf(s.slice(-1)) + 1]; }; // next sibling
  AUX.ps = ({ s }) => s.length ? kids.get(s.slice(0, -1)).join('') : '-'; // whole sibling set
  const { cost, st0 } = require('./r.js');
  parentPort.on('message', j => parentPort.postMessage(cost({ feats: [...st0.feats, ...j.f], Z: [...st0.Z, ...j.z] }, j.o || {})));
} else {
  const specs = process.argv.slice(2); const jobs = [];
  const ZS = []; for (let z = 0; z < 125; z += 3) ZS.push(z);
  for (const sp of specs) for (const z of ZS) jobs.push({ sp, f: [sp], z: [z] });
  jobs.unshift({ sp: 'base', f: [], z: [] });
  const res = []; let q = 0, done = 0; const NW = 9;
  for (let w = 0; w < NW; w++) { const wk = new Worker(__filename); const nx = () => { if (q < jobs.length) { const j = q++; wk.once('message', r => { res[j] = r; done++; nx(); if (done == jobs.length) fin(); }); wk.postMessage(jobs[j]); } else wk.terminate(); }; nx(); }
  function fin() { const base = res[0]; const by = {}; jobs.forEach((j, i) => { if (i && (!by[j.sp] || res[i] < by[j.sp][0])) by[j.sp] = [res[i], j.z[0]]; });
    for (const sp of specs) console.log(sp, (by[sp][0] - base).toFixed(2), 'z', by[sp][1]); process.exit(0); }
}
