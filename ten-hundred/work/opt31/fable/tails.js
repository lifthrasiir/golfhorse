// tail statistics: tail = rest of a word after the first prefix with subtree count 1
const { WORDS, CNT } = require('./lib.js');
const m = new Map(); let n = 0, letters = 0;
for (const w of WORDS) { let i = 0; while (i <= w.length && CNT.get(w.slice(0, i)) > 1) i++; if (i > w.length) continue; const t = w.slice(i); n++; letters += t.length; m.set(t, (m.get(t) || 0) + 1); }
let H = 0; for (const c of m.values()) H -= c * Math.log2(c / n);
console.log('tails', n, 'distinct', m.size, 'letters', letters, 'order-0 oracle entropy bits/tail', (H / n).toFixed(2), 'total B', (H / 8).toFixed(0), '+ dictionary of distinct tails not counted');
console.log([...m].sort((a, b) => b[1] - a[1]).slice(0, 15).map(x => JSON.stringify(x[0]) + x[1]).join(' '));
