// Parametric CM harness for the wordle trie (bitmap representation).
// cost(cfg) -> ideal bits.  cfg = {P: position order, A: alphabet, feats: [fn(st)->string], sel: fn(st)->string,
//   a: count prior, w0: initial weight, lr: learning rate}
const fs = require('fs');
const W = fs.readFileSync(__dirname + '/../wordle.txt', 'utf8').trim().split('\n');
const V = new Set('aeiouy');

// Enumerate decisions: for each node (DFS in A order over positions P), for each letter in A: is it a child?
function decisions(P, A) {
  const out = [];
  const set = new Set(W);
  // prefixes keyed by letters at P[0..d-1]
  const pre = P.map((_, d) => new Set(W.map(w => P.slice(0, d + 1).map(i => w[i]).join(''))));
  const rec = (w, d) => {
    let k = 0, prev = '', kids = '';
    for (const c of A) {
      const key = P.slice(0, d).map(i => w[i]).join('') + c;
      const b = pre[d].has(key) ? 1 : 0;
      out.push({ w: w.slice(), d, p: P[d], c, k, prev, kids, b });
      if (b) {
        if (d < 4) { w[P[d]] = c; rec(w, d + 1); w[P[d]] = undefined; }
        k++; prev = c; kids += c;
      }
    }
  };
  rec([, , , , ,], 0);
  return out;
}

// Unary: after each child (and at the start) walk letters after the previous child: L = "is it c?";
// after each child M = "another child?". The first child always exists; the last letter is implied.
function decisionsU(P, A) {
  const out = [];
  const pre = P.map((_, d) => new Set(W.map(w => P.slice(0, d + 1).map(i => w[i]).join(''))));
  const rec = (w, d) => {
    const base = P.slice(0, d).map(i => w[i]).join('');
    const ch = [...A].filter(c => pre[d].has(base + c));
    let k = 0, prev = '', l = 0;
    for (;;) {
      for (; l < A.length; l++) {
        const c = A[l], b = A[l] === ch[k] ? 1 : 0;
        if (l < A.length - 1) out.push({ w: w.slice(), d, p: P[d], c, k, prev, b, t: 'L' });
        if (b) break;
      }
      const c = A[l];
      if (d < 4) { w[P[d]] = c; rec(w, d + 1); w[P[d]] = undefined; }
      k++; prev = c; l++;
      const more = k < ch.length ? 1 : 0;
      if (l < A.length) out.push({ w: w.slice(), d, p: P[d], c: '', k, prev, b: more, t: 'M' });
      if (!more) break;
    }
  };
  rec([, , , , ,], 0);
  return out;
}

function cost(cfg, D) {
  const { feats, sel, a = 0.25, w0 = 0.3, lr = 1 / 70 } = cfg;
  const T = new Map(), M = new Map();
  let bits = 0;
  const n = feats.length;
  for (const st of D) {
    const keys = feats.map((f, j) => j + ':' + f(st));
    const cs = keys.map(k => T.get(k) || (T.set(k, [0, 0]), T.get(k)));
    const s = sel ? sel(st) : '';
    let w = M.get(s); if (!w) M.set(s, w = new Float64Array(n).fill(w0));
    const x = cs.map(c => Math.log((c[1] + a) / (c[0] + a)));
    let t = 0; for (let j = 0; j < n; j++) t += w[j] * x[j];
    let p = 1 / (1 + Math.exp(-t));
    p = Math.min(Math.max(p, 1e-6), 1 - 1e-6);
    bits -= Math.log2(st.b ? p : 1 - p);
    const g = (st.b - p) * lr;
    for (let j = 0; j < n; j++) w[j] += g * x[j];
    for (const c of cs) c[st.b]++;
  }
  return bits;
}

const L = (st, i) => st.w[i] || '_';
// letter classes (default vowel/consonant); setClasses('aeiou,y') -> class index per group, rest 'c'
let CL = {}; for (const ch of 'abcdefghijklmnopqrstuvwxyz') CL[ch] = V.has(ch) ? 'v' : 'c';
const setClasses = s => { CL = {}; for (const ch of 'abcdefghijklmnopqrstuvwxyz') CL[ch] = 'c'; s.split(',').forEach((g, i) => { for (const ch of g) CL[ch] = '' + i; }); };
const vc = ch => ch ? CL[ch] : '_';
module.exports = { W, V, decisions, decisionsU, cost, L, vc, setClasses };
