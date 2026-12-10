// baseline in own framework + breakdown
const { Rec, WORDS, SET, PRE, CNT, fmt } = require('./lib.js');
const AL = "_oeaiusrylhtnpgwcmkbdqvjfzx";
const rec = Rec(); let F, $, A, z, Q, l, c, b, m, out = [];
const BIT = (D) => { let b, t;
  if (D >= 0) { b = D ? PRE.has($ + AL[D]) : SET.has($); t = D ? 'L' + +b : 'E'; }
  else { b = false; for (let k = l + 1; k <= 26; k++) if (PRE.has($ + AL[k])) { b = true; break; } t = 'M'; }
  const tail = CNT.get($) == 1 ? 't' : 'n';
  return rec.bit(b, process.argv[2] == 'd' ? 'd' + Math.min($.length, 9) : t + tail); };
F = D => [6, 1, 2, 3].flatMap(j => [$, A].map(v => (c = F[c = v.slice(-j) + j + D] = F[c] || [z, z / 3], rec.log(c[0] / c[1], [D < 0, j, v < $, !A[j]]), c))).map(c => c[+b] += z, b = BIT(D)) | b;
for ([$, A, z] of Q = [["", "1", 8]]) for (l = -1; F(++l) ? F(~l >> 3, l ? Q.push([$ + AL[l], A + +(l > 5), z * 2]) : out.push($)) : 1;);
const r = rec.score(415, { brk: 1 }); console.log(fmt('base', r));
for (const k of Object.keys(r.by).sort()) console.log(k, r.by[k][0], r.by[k][1].toFixed(1));
if (process.argv[2] == 'w') r.keys.forEach((k, i) => console.log(k.padEnd(24), r.w[i].toFixed(3), r.q[i], r.L[r.q[i]].toFixed(3)));
