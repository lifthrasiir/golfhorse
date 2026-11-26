const cp = require('child_process');
const P = []; (function g(a, r) { if (!r.length) P.push(a); for (const x of r) g(a + x, r.replace(x, '')); })('', '01234');
if (process.argv[2]) { const { cost, T0 } = require('./m.js'); console.log(process.env.PERM, cost(T0).toFixed(1)); }
else { let next = 0; const go = () => { if (next >= P.length) return; const p = P[next++]; cp.execFile('node', [__filename, 1], { env: { ...process.env, PERM: p } }, (e, so) => { process.stdout.write(so); go(); }); }; for (let w = 0; w < 9; w++) go(); }
