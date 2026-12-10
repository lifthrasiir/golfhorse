// length-first: one trie per word length (BFS across all lengths simultaneously), no E decisions.
const { Rec, WORDS, SET, PRE, CNT, fmt } = require('./lib.js');
const AL = "_oeaiusrylhtnpgwcmkbdqvjfzx";
const mode = process.argv[2] || '';
const has = (s) => mode.includes(s);
const maxL = Math.max(...WORDS.map(w => w.length));
const PL = new Set(); for (const w of WORDS) for (let i = 0; i <= w.length; i++) PL.add(w.length + ':' + w.slice(0, i));
const hist = {}; for (const w of WORDS) hist[w.length] = (hist[w.length] || 0) + 1;
if (has('h')) { console.log(hist, 'nodes', PL.size, 'trie', PRE.size); }
const rec = Rec(); let F = {}, Q = [], out = [];
function dec(D, $, A, z, r, b, tag) {
  const cs = [];
  const add = (k, wk) => { const c = F[k] = F[k] || [z, z / 3]; rec.log(c[0] / c[1], wk); cs.push(c); };
  for (const j of [6, 1, 2, 3]) {
    add($.slice(-j) + j + D + (has('s') ? 'r' + Math.min(r, 3) : ''), [D < 0, j, 0, !A[j]]);
    add(A.slice(-j) + j + D + (has('a') ? 'r' + r : has('b') ? 'r' + Math.min(r, 2) : ''), [D < 0, j, 1, !A[j]]);
  }
  if (has('R')) add('R' + r + D, [D < 0, 'R']);
  if (has('S')) add('S' + r + D + $.slice(-1), [D < 0, 'S']);
  if (has('N')) add('N' + (r + $.length) + D + $.slice(-1), [D < 0, 'N']);
  if (has('P')) add('P' + r + D + A.slice(-2), [D < 0, 'P']);
  rec.bit(b, tag); for (const c of cs) c[+b] += z; return b;
}
for (let n = 1; n <= maxL; n++) if (hist[n]) Q.push(["", "1", 8, n]);
for (const [$, A, z, n] of Q) {
  const r = n - $.length;
  if (!r) { out.push($); continue; }
  let more = 1;
  for (let l = 1; l <= 26 && more; l++) {
    const ch = $ + AL[l], p = PL.has(n + ':' + ch);
    dec(l, $, A, z, r, p, 'L' + +p); if (!p) continue;
    Q.push([ch, A + +(l > 5), z * 2, n]);
    more = 0; for (let k = l + 1; k <= 26; k++) if (PL.has(n + ':' + $ + AL[k])) more = 1;
    dec(~l >> 3, $, A, z, r, more, 'M');
  }
}
if (out.length != 963 || new Set(out).size != 963) throw out.length;
const r = rec.score(415, { brk: 1 }); console.log(fmt('len ' + mode, r));
for (const k of Object.keys(r.by).sort()) console.log(k, r.by[k][0], r.by[k][1].toFixed(1));
