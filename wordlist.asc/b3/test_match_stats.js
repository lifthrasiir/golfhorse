const fs = require('fs');
const W = fs.readFileSync('/Users/senokay/Works/git/golfhorse/wordlist.asc/wordlist.asc', 'utf8').split('\n').filter(Boolean);
const ORD = 'seiarlntoudygmcpbhfvwkzxjq';
const rank = {}; [...ORD].forEach((c, i) => rank[c] = i);

// Build trie
function Node() { return { w: 0, ch: [], mask: 0 }; }
const root = Node();
for (const w of W) {
  let n = root;
  for (const c of w) {
    let k = n.ch.find(x => x[0] == c);
    if (!k) n.ch.push(k = [c, Node()]);
    n = k[1];
  }
  n.w = 1;
}
(function srt(n) {
  n.ch.sort((a, b) => rank[a[0]] - rank[b[0]]);
  n.mask = n.w ? (1 << 26) : 0;
  for (const [c, ch] of n.ch) {
    n.mask |= (1 << rank[c]);
    srt(ch);
  }
})(root);

// Simulate DFS order and see how often s.slice(k) was ALREADY completely visited!
const visited = new Map(); // s -> mask (populated AFTER dfs(s) finishes, or even as s is visited!)
const seenWords = new Set();

let totalNodes = 0;
let hitAny = 0;
const hitByK = {};
let decE = { total: 0, hit: 0, m1_b1: 0, m1_b0: 0, m0_b1: 0, m0_b0: 0 };
let decM = { total: 0, hit: 0, m1_b1: 0, m1_b0: 0, m0_b1: 0, m0_b0: 0 };
let decL = { total: 0, hit: 0, m1_b1: 0, m1_b0: 0, m0_b1: 0, m0_b0: 0 };

function dfs(n, s) {
  totalNodes++;
  // Find longest suffix s.slice(k) (k >= 1, len >= 2) in visited
  let bestMask = -1, bestK = -1;
  for (let k = 1; k <= s.length - 2; k++) {
    const m = visited.get(s.slice(k));
    if (m !== undefined) { bestMask = m; bestK = k; break; }
  }
  if (bestMask >= 0) {
    hitAny++;
    hitByK[bestK] = (hitByK[bestK] || 0) + 1;
  }

  // E
  if (s) {
    decE.total++;
    if (bestMask >= 0) {
      decE.hit++;
      const mb = (bestMask >>> 26) & 1;
      if (mb && n.w) decE.m1_b1++;
      else if (mb && !n.w) decE.m1_b0++;
      else if (!mb && n.w) decE.m0_b1++;
      else decE.m0_b0++;
    }
  }
  if (n.w) seenWords.add(s);

  let last = -1, k = 0;
  for (;;) {
    const ch = n.ch[k];
    if (!(k === 0 && !n.w && s)) {
      decM.total++;
      if (bestMask >= 0) {
        decM.hit++;
        const mb = ((bestMask & ((1 << 26) - 1)) >>> (last + 1)) ? 1 : 0;
        const b = ch ? 1 : 0;
        if (mb && b) decM.m1_b1++;
        else if (mb && !b) decM.m1_b0++;
        else if (!mb && b) decM.m0_b1++;
        else decM.m0_b0++;
      }
    }
    if (!ch) break;
    const r = rank[ch[0]];
    for (let l = last + 1; l < 25; l++) {
      decL.total++;
      const b = l === r ? 1 : 0;
      if (bestMask >= 0) {
        decL.hit++;
        const mb = (bestMask >>> l) & 1;
        if (mb && b) decL.m1_b1++;
        else if (mb && !b) decL.m1_b0++;
        else if (!mb && b) decL.m0_b1++;
        else decL.m0_b0++;
      }
      if (b) break;
    }
    dfs(ch[1], s + ch[0]);
    last = r;
    k++;
  }
  visited.set(s, n.mask);
}
dfs(root, '');

console.log(`Nodes: ${totalNodes}, Root-anchored suffix match hits (len>=2): ${hitAny} (${(100*hitAny/totalNodes).toFixed(1)}%)`);
console.log('Hits by prefix len k:', hitByK);
for (const [name, d] of [['E', decE], ['M', decM], ['L', decL]]) {
  const m1 = d.m1_b1 + d.m1_b0, m0 = d.m0_b1 + d.m0_b0;
  console.log(`${name}: hit ${d.hit}/${d.total} (${(100*d.hit/d.total).toFixed(1)}%) | when match=1: P(b=1)=${(100*d.m1_b1/m1).toFixed(1)}% (${d.m1_b1}/${m1}) | when match=0: P(b=1)=${(100*d.m0_b1/m0).toFixed(1)}% (${d.m0_b1}/${m0})`);
}
