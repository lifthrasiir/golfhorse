// Experiment harness: trie-DFS decisions + context mixing; prints cost in bytes (at 7 bits/byte).
const fs = require('fs');
const W = fs.readFileSync(__dirname + '/../wordlist.asc', 'utf8').split('\n').filter(x => x);
const ORD = process.env.ORD || 'esiarntolcdugpmhbyfvkwzxjq';
const rank = {}; [...ORD].forEach((c, i) => rank[c] = i);

// build trie
function Node() { return { w: 0, ch: [] }; }
const root = Node();
for (const w of W) { let n = root; for (const c of w) { let k = n.ch.find(x => x[0] == c); if (!k) n.ch.push(k = [c, Node()]); n = k[1]; } n.w = 1; }
(function srt(n) { n.ch.sort((a, b) => rank[a[0]] - rank[b[0]]); n.ch.forEach(x => srt(x[1])); })(root);

// decision list: {t, l, p, k(childIdx), prev(prev sibling rank), e(is word)}
const D = []; let PW = ''; const OUT = [];
function fam(st, max) { const r = []; for (let i = OUT.length - 1; i >= 0 && r.length < max && OUT[i].startsWith(st) && OUT[i].length > st.length; i--) r.push(OUT[i].slice(st.length)); return r; }
(function dfs(n, p, wa) {
  if (p) D.push({ t: 0, p, wa, pw: PW, on: OUT.length, b: n.w });
  if (n.w) { PW = p; OUT.push(p); }
  if (n.w) wa = [p.length, ...wa];
  let last = -1, k = 0;
  if (ORD.includes('$')) {
    const NA = ORD.length, EN = rank['$'];
    for (; ;) {
      const c = n.ch[k], r = c ? rank[c[0]] : EN;
      // candidates after last, skipping $ if impossible (no children yet and not a word)
      const cand = []; if (!(k == 0 && !n.w && p) && last > EN) cand.push(EN); for (let l = last + 1; l < NA; l++) if (!(l == EN && k == 0 && !n.w && p)) cand.push(l);
      for (let i = 0; i < cand.length - 1; i++) { const l = cand[i]; D.push({ t: l == EN ? 1 : 2, p, wa, pw: PW, k, e: n.w, last, l, b: l == r ? 1 : 0 }); if (l == r) break; }
      if (!c) break;
      dfs(c[1], p + c[0], wa);
      last = r; k++;
    }
    return;
  }
  for (; ;) {
    const c = n.ch[k];
    if (!(k == 0 && !n.w && p)) D.push({ t: 1, p, wa, pw: PW, on: OUT.length, k, e: n.w, last, b: c ? 1 : 0 });
    if (!c) break;
    const r = rank[c[0]];
    for (let l = last + 1; l < 25; l++) { D.push({ t: 2, p, wa, pw: PW, on: OUT.length, k, e: n.w, last, l, b: l == r ? 1 : 0 }); if (l == r) break; }
    dfs(c[1], p + c[0], wa);
    last = r; k++;
  }
})(root, '', []);
console.error('decisions', D.length);
function famAt(d, st, max) { const r = []; for (let i = d.on - 1; i >= 0 && r.length < max && OUT[i].startsWith(st) && OUT[i].length > st.length; i--) r.push(OUT[i].slice(st.length)); return r; }
module.exports = { D, W, ORD, rank, famAt };
