const fs = require('fs');
const W = fs.readFileSync('/Users/senokay/Works/git/golfhorse/wordlist.asc/wordlist.asc', 'utf8').split('\n').filter(Boolean);

// Collect all trie prefixes
const nodes = new Set();
for (const w of W) {
  for (let i = 1; i <= w.length; i++) nodes.add(w.slice(0, i));
}
console.log('Total non-empty trie nodes:', nodes.size);

// For each ordered pair of starting letters (A, B), count how many nodes starting with B
// have a longest root-anchored suffix starting with A (or ANY root-anchored suffix starting with A)
// Specifically, if we visit A before B, B benefits by pairs[A][B]
const alpha = 'abcdefghijklmnopqrstuvwxyz';
const idx = {}; [...alpha].forEach((c, i) => idx[c] = i);

// Weight each node by its longest root-anchored suffix (len >= 3, or len >= 2)
const pairW = Array.from({length: 26}, () => new Float64Array(26));
for (const s of nodes) {
  if (s.length < 3) continue;
  const b = idx[s[0]];
  // check suffixes s.slice(k) for k = 1..s.length-3 (match len >= 3)
  for (let k = 1; k <= s.length - 3; k++) {
    const sub = s.slice(k);
    if (nodes.has(sub)) {
      const a = idx[sub[0]];
      if (a !== b) {
        // Longer match is much more valuable! Weight by match length
        pairW[a][b] += (sub.length >= 4 ? sub.length : 1);
      }
      break; // longest root-anchored suffix
    }
  }
}

// Compute score for a given order
function score(ord) {
  let s = 0;
  for (let i = 0; i < 26; i++)
    for (let j = i + 1; j < 26; j++)
      s += pairW[ord[i]][ord[j]];
  return s;
}

const curOrd = [...'seiarlntoudygmcpbhfvwkzxjq'].map(c => idx[c]);
console.log('Current b order score:', score(curOrd));

// Simulated annealing / local search for best root order
let best = curOrd.slice(), bestS = score(best);
for (let trial = 0; trial < 20; trial++) {
  let ord = curOrd.slice();
  if (trial > 0) {
    for (let i = 25; i > 0; i--) {
      const j = Math.floor(Math.random() * (i + 1));
      [ord[i], ord[j]] = [ord[j], ord[i]];
    }
  }
  let imp = true;
  while (imp) {
    imp = false;
    // try all moves (remove i, insert at j)
    let curS = score(ord);
    for (let i = 0; i < 26; i++) {
      const x = ord[i];
      ord.splice(i, 1);
      let bj = i, bs = curS;
      for (let j = 0; j < 26; j++) {
        ord.splice(j, 0, x);
        const sc = score(ord);
        if (sc > bs) { bs = sc; bj = j; }
        ord.splice(j, 1);
      }
      ord.splice(bj, 0, x);
      if (bs > curS) { curS = bs; imp = true; }
    }
  }
  const sc = score(ord);
  if (sc > bestS) { bestS = sc; best = ord.slice(); }
}

const bestStr = best.map(i => alpha[i]).join('');
console.log('Optimal root order:', bestStr, 'score:', bestS, `(+${(100*(bestS/score(curOrd)-1)).toFixed(1)}%)`);

// Count exact hits (len >= 3 and len >= 4) under curOrd vs bestStr
for (const [label, ordStr] of [['current b', 'seiarlntoudygmcpbhfvwkzxjq'], ['optimal b0', bestStr], ['reverse b', [...'seiarlntoudygmcpbhfvwkzxjq'].reverse().join('')]]) {
  const pos = {}; [...ordStr].forEach((c, i) => pos[c] = i);
  let h2 = 0, h3 = 0, h4 = 0, h5 = 0;
  for (const s of nodes) {
    for (let k = 1; k <= s.length - 2; k++) {
      const sub = s.slice(k);
      if (nodes.has(sub) && pos[sub[0]] < pos[s[0]]) {
        const L = sub.length;
        if (L >= 2) h2++;
        if (L >= 3) h3++;
        if (L >= 4) h4++;
        if (L >= 5) h5++;
        break;
      }
    }
  }
  console.log(`  ${label.padEnd(12)}: len>=2:${h2}  len>=3:${h3}  len>=4:${h4}  len>=5:${h5}`);
}
