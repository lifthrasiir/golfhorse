// True decision bits for the bitmap trie DFS in alphabet order Y (forward position order).
const { W } = require('./cm.js');
function bits(Y) {
  const pre = [1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n))));
  const out = [];
  const rec = s => { for (const c of Y) { const b = pre[s.length].has(s + c) ? 1 : 0; out.push(b); if (b && s.length < 4) rec(s + c); } };
  rec('');
  return out;
}
module.exports = { bits, W };
