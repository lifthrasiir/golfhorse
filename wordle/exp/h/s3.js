// node s3.js sens.json hits.json [NB] : bases = the sens state plus random disjoint sets of cheap swaps / z steps (additive estimate),
// each scanned over a1 constant K (around the K that puts v at the R=i=1 window), init divisor and mixer rate; hits costed with fr.js
const fs = require('fs'), { Worker } = require('worker_threads'); const G = __dirname + '/../g/';
const O = JSON.parse(fs.readFileSync(process.argv[2])), b = O[0], NB = +(process.argv[4] || 40);
const T = 63 / 144 + 58 / 144 ** 2 + .5 / 144 ** 2, SLOPE = .002; // dv per unit of K near 250
const mv = O.slice(1).map(x => ({ ...x, dc: x.cost - b.cost, dv: x.v - b.v })).filter(x => x.dc < .03);
let seed = 7; const rnd = () => (seed = (seed * 1103515245 + 12345) % 2147483648) / 2147483648;
const idx = m => m.m[0] == 's' ? m.m.slice(1).split(',').map(Number) : [+m.m.slice(1).match(/^\d+/)[0]];
const apply = (s, m) => { if (m.m[0] == 's') { const [a, c] = idx(m), f = [...s.feats], Z = [...s.Z];[f[a], f[c]] = [f[c], f[a]];[Z[a], Z[c]] = [Z[c], Z[a]]; return { ...s, feats: f, Z }; }
  const j = idx(m)[0], Z = [...s.Z]; Z[j] = m.s.Z[j]; return { ...s, Z }; };
const K0 = +b.s.opt.a1e.match(/\*(\d+)$/)[1];
const bases = [];
for (let n = 0; n < NB * 20 && bases.length < NB; n++) { let s = b.s, used = new Set(), dv = 0, dc = 0; const want = T - b.v - (rnd() * 12 - 6) * SLOPE; // leave some K slack
  const sh = [...mv].sort(() => rnd() - .5);
  for (const m of sh) { if (Math.abs(want - dv) < .003) break; if (Math.sign(m.dv) != Math.sign(want - dv) || Math.abs(m.dv) > Math.abs(want - dv) + .003) continue; const ix = idx(m); if (ix.some(i => used.has(i))) continue; ix.forEach(i => used.add(i)); s = apply(s, m); dv += m.dv; dc += m.dc; }
  if (Math.abs(want - dv) < .004) bases.push({ s, Kc: Math.round(K0 + (T - b.v - dv) / SLOPE), dc }); }
console.error('bases', bases.length);
const { mk } = require(G + 'mkg.js'); const w0s = []; for (let w = 225; w <= 300; w++) w0s.push(w); const lrs = []; for (let l = 55; l <= 63; l++) lrs.push(l);
const jobs = []; bases.forEach((B, k) => { for (let K = B.Kc - 5; K <= B.Kc + 5; K++) jobs.push({ k, s: { ...B.s, opt: { ...B.s.opt, a1e: '.9**z*' + K } } }); });
const NW = +(process.env.NW || 9); const ws = [...Array(NW)].map(() => new Worker(__dirname + '/vw.js')); let q = 0, done = 0; const hits = [];
ws.forEach(w => { const nx = () => { if (q >= jobs.length) { if (++done == NW) fin(); return; } const J = jobs[q++]; w.once('message', r => { r.h.forEach(h => hits.push({ s: { ...J.s, lr: h[1], opt: { ...J.s.opt, w0e: 'j/' + h[0] } }, v: h[2] })); nx(); }); w.postMessage({ src: mk(J.s), w0s, lrs }); }; nx(); });
function fin() { ws.forEach(w => w.terminate()); process.env.WK = 'fr.js'; const { run, end } = require(G + 'pool.js');
  run(hits.map(h => h.s)).then(r => { const out = hits.map((h, i) => ({ st: h.s, cost: r[i], v: h.v })).sort((a, c) => a.cost - c.cost); fs.writeFileSync(process.argv[3], JSON.stringify(out));
    console.log('hits', out.length); out.slice(0, 10).forEach(o => console.log(o.cost.toFixed(2), o.st.lr, o.st.opt.w0e, o.st.opt.a1e)); end(); }); }
