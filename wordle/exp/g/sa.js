// node sa.js state.json best.json [hours] : annealed random multi-move search over contexts, z, order, lr, init divisor.
// Objective = data + T bytes + P bytes (as s2.js). Batches of NW candidates with 1-3 moves; the best of a batch is accepted if
// better, or with prob exp(-d/TEMP). The global best is written to best.json. env WK NW TEMP SEED
const fs = require('fs'); const { run, end } = require('./pool.js'); const { code } = require('../e/mk.js');
let cur = JSON.parse(fs.readFileSync(process.argv[2])); const bf = process.argv[3], HRS = +(process.argv[4] || 4);
const NW = +(process.env.NW || 10), TEMP0 = +(process.env.TEMP || .3);
let seed = +(process.env.SEED || 1); const rnd = () => (seed = (seed * 1103515245 + 12345) % 2147483648) / 2147483648, ri = n => rnd() * n | 0;
const badc = v => [34, 92, 10, 13].includes(v), BADZ = z => z < 0 || z > 126 || badc(z);
const by = v => v < 128 ? 1 : v < 2048 ? 2 : 3, tb = sp => by(code(sp));
const obj = (c, s) => c + s.feats.reduce((a, f) => a + tb(f), 0) + s.Z.length;
const okf = (sp, feats) => !badc(code(sp)) && !feats.includes(sp) && sp[2] != '1';
const W0N = s => +s.opt.w0e.match(/^j\/(\d+)$/)[1];
const move = s0 => { const s = { ...s0, feats: [...s0.feats], Z: [...s0.Z], opt: { ...s0.opt } }; const n = s.feats.length; const t = ri(100);
  if (t < 30) { const j = ri(n), p = ri(7), f = s.feats[j], v = '012'[ri(3)]; const g = f.slice(0, p) + v + f.slice(p + 1); if (g != f && okf(g, s.feats)) s.feats[j] = g; s.note = 'mut'; }
  else if (t < 55) { const j = ri(n); const z = s.Z[j] + [1, -1, 2, -2, 11, -11, 3, -3][ri(8)]; if (!BADZ(z)) s.Z[j] = z; s.note = 'z'; }
  else if (t < 70) { const a = ri(n), b = ri(n);[s.feats[a], s.feats[b]] = [s.feats[b], s.feats[a]];[s.Z[a], s.Z[b]] = [s.Z[b], s.Z[a]]; s.note = 'swap'; }
  else if (t < 80) { const j = ri(n), g = [...Array(7)].map(_ => '012'[ri(3)]).join(''); if (okf(g, s.feats)) s.feats[j] = g; s.note = 'repl'; }
  else if (t < 85 && n > 20) { const j = ri(n); s.feats.splice(j, 1); s.Z.splice(j, 1); s.note = 'rm'; }
  else if (t < 90) { const g = [...Array(7)].map(_ => '012'[ri(3)]).join(''), z = [57, 69, 81, 93, 115, 45, 23][ri(7)], j = ri(n + 1); if (okf(g, s.feats)) { s.feats.splice(j, 0, g); s.Z.splice(j, 0, z); } s.note = 'add'; }
  else if (t < 95) { s.lr = Math.max(30, s.lr + [1, -1, 2, -2][ri(4)]); s.note = 'lr'; }
  else { s.opt.w0e = 'j/' + (W0N(s) + [3, -3, 7, -7][ri(4)]); s.note = 'w0'; }
  return s; };
(async () => {
  let [c0] = await run([cur]); let co = obj(c0, cur), best = co, bst = cur; console.log('start', co.toFixed(2));
  const T1 = Date.now() + HRS * 3600e3; let it = 0;
  while (Date.now() < T1) { it++; const temp = TEMP0 * (1 - (Date.now() - (T1 - HRS * 3600e3)) / (HRS * 3600e3));
    const C = [...Array(NW)].map(() => { let s = cur; const m = 1 + ri(3); const notes = []; for (let k = 0; k < m; k++) { s = move(s); notes.push(s.note); } s.note = notes.join('+'); return s; });
    const r = await run(C); const o = r.map((c, i) => obj(c, C[i])); const bi = o.indexOf(Math.min(...o)); const d = o[bi] - co;
    if (d < 0 || rnd() < Math.exp(-d / Math.max(temp, 1e-3))) { cur = C[bi]; co = o[bi]; }
    if (co < best - 1e-3) { best = co; bst = cur; fs.writeFileSync(bf, JSON.stringify(bst)); console.log(new Date().toTimeString().slice(0, 8), 'best', best.toFixed(2), cur.feats.length, cur.note); }
    if (it % 50 == 0) console.log(new Date().toTimeString().slice(0, 8), 'it', it, 'cur', co.toFixed(2), 'best', best.toFixed(2), 'T', temp.toFixed(3)); }
  console.log('final', best.toFixed(2)); end();
})();
