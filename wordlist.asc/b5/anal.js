// cost breakdown by decision type, using cached Q (Float64) from build4
const fs = require('fs');
const W = fs.readFileSync(__dirname + '/../wordlist.asc', 'utf8').split('\n').filter(Boolean);
const b = 'seyirlnouatgmdcphbwfvqjxzk', b0 = 'vctlgsfwhbkjmpadyeirzoqnux';
const buf = fs.readFileSync(process.argv[2]); const Q = new Float64Array(buf.buffer, buf.byteOffset, buf.length / 8);
const rank = {}, rank0 = {}; [...b].forEach((c, i) => rank[c] = i); [...b0].forEach((c, i) => rank0[c] = i);
const root = { w: 0, ch: [] };
for (const w of W) { let n = root; for (const c of w) { let k = n.ch.find(x => x[0] == c); if (!k) n.ch.push(k = [c, { w: 0, ch: [] }]); n = k[1]; } n.w = 1; }
(function srt(n, isR) { const rk = isR ? rank0 : rank; n.ch.sort((a, bb) => rk[a[0]] - rk[bb[0]]); for (const x of n.ch) srt(x[1], false); })(root, true);
let J = 0; const st = {}; const L2 = Math.log2(144);
const add = (key, bit) => { const c = -Math.log2(bit ? Q[J] : 1 - Q[J]) / L2; J++; (st[key] = st[key] || [0, 0])[0] += c; st[key][1]++; };
(function dfs(n, s) {
  if (s) add('e' + Math.min(s.length, 9), n.w);
  if (!s) { for (const ch of n.ch) dfs(ch[1], ch[0]); return; }
  let last = -1, k = 0;
  for (;;) { const c = n.ch[k]; if (!(k === 0 && !n.w)) add('m' + ((n.w) + 2 * !k), c ? 1 : 0); if (!c) break;
    const r = rank[c[0]]; for (let l = last + 1; l < 25; l++) { add('l' + b[l], l === r ? 1 : 0); if (l === r) break; }
    dfs(c[1], s + c[0]); last = r; k++; }
})(root, '');
const tot = Object.values(st).reduce((a, x) => a + x[0], 0);
console.log('total', tot.toFixed(1), 'decisions', J, Q.length);
for (const [k, v] of Object.entries(st).sort((a, b) => b[1][0] - a[1][0])) console.log(k.padEnd(4), v[0].toFixed(1).padStart(9), v[1].toString().padStart(8), (v[0] / v[1] * L2).toFixed(3));
