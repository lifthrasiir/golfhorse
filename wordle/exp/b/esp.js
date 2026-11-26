// Count-first + ESP-conditioned subset model. Per node: unary count decisions (mixing count contexts + ESP prior),
// then children given the count via elementary symmetric polynomials of per-letter odds from the letter mixer.
const fs = require('fs');
const W = fs.readFileSync(__dirname + '/../../wordle.txt', 'utf8').trim().split('\n');
const Y = process.env.Y || 'uoaieynsbdrltcfmphxwgkzjvq';
const pre = [0, 1, 2, 3, 4, 5].map(n => new Set(W.map(w => w.slice(0, n))));
const V = x => Y.search(x) < 6;
const NODES = []; { let P = ['']; for (let L = 0; L < 5; L++) { const nx = []; for (const s of P) { const ch = [...Y].map(c => +pre[L + 1].has(s + c)); NODES.push({ s, ch }); [...Y].forEach((c, j) => ch[j] && nx.push(s + c)); } P = nx; } }
// letter key for feature v (v<81: 4 position digits) and count key
const pk = (s, dg) => [...s].map((x, j) => [, V(x), x][dg[j]]).join(',');
const kc = new Map(); const kid = k => { let i = kc.get(k); if (i === undefined) kc.set(k, i = kc.size); return i; };
function cost(LF, CF, o = {}) {
  const { lr = 800, clr = 800, pri = .2, inc = 6, w0 = .04, cw0 = .04, ew0 = 1, train = "ind", lv, useE = 1 } = o;
  const ldg = LF.map(v => v.toString(3).padStart(5, "0")), cdg = CF.map(v => v.toString(3).padStart(4, '0'));
  const cnt = new Map(); const get = k => cnt.get(k) || 0;
  const nL = LF.length, nC = CF.length;
  const lw = new Float64Array(5 * nL).fill(w0), cw = new Float64Array(5 * (nC + 1)); for (let d = 0; d < 5; d++) { for (let j = 0; j < nC; j++) cw[d * (nC + 1) + j] = cw0; cw[d * (nC + 1) + nC] = ew0; }
  let bits = 0; const x = new Float64Array(nL), od = new Float64Array(26), X = []; for (let j = 0; j < 26; j++) X.push(new Float64Array(nL));
  const KL = [], KC = [];
  for (const { s, ch } of NODES) {
    const d = s.length, n = ch.reduce((a, b) => a + b, 0);
    // letter odds
    for (let j = 0; j < 26; j++) {
      const c = Y[j]; let lg = 0; KL[j] = [];
      for (let f = 0; f < nL; f++) { const k = "L" + f + pk(s, ldg[f].slice(1)) + c + [, n, n > 1][ldg[f][0]]; KL[j][f] = k; const y = (get(k + '0') + 1) / (get(k + '1') + pri); X[j][f] = -Math.log(y); lg += lw[d * nL + f] * X[j][f]; }
      od[j] = Math.exp(Math.max(-40, Math.min(40, lg)));
    }
    // ESP table Z[j][r] over letters j..25
    const Z = []; Z[26] = [1]; for (let j = 25; j >= 0; j--) { const a = Z[j + 1], b = [a[0]]; for (let r = 1; r <= 26 - j; r++) b[r] = (a[r] || 0) + od[j] * a[r - 1]; Z[j] = b; }
    // count decisions n>m for m=1..
    const S = Z[0]; const suf = []; let acc = 0; for (let r = 26; r >= 0; r--) { acc += S[r] || 0; suf[r] = acc; }
    const cb = d * (nC + 1);
    for (let m = 1; m < 26; m++) {
      const b = n > m ? 1 : 0;
      const pe = Math.min(1 - 1e-9, Math.max(1e-9, suf[m + 1] / suf[m])); const xe = Math.log(pe / (1 - pe));
      let lg = useE ? cw[cb + nC] * xe : 0; const xs = [];
      for (let f = 0; f < nC; f++) { const k = 'C' + f + pk(s, cdg[f]) + '#' + m; KC[f] = k; const y = (get(k + '0') + 1) / (get(k + '1') + pri); xs[f] = -Math.log(y); lg += cw[cb + f] * xs[f]; }
      const p = 1 / (1 + Math.exp(-lg)), e = -Math.log2(b ? p : 1 - p); bits += e; if (lv) lv[d * 2] += e;
      const err = b - p; for (let f = 0; f < nC; f++) { cw[cb + f] += err * xs[f] / clr; const k = KC[f] + b; cnt.set(k, get(k) + inc); } cw[cb + nC] += err * xe / clr;
      if (!b) break;
    }
    // subset given n
    let r = n;
    for (let j = 0; j < 26 && r > 0; j++) {
      const b = ch[j];
      if (r < 26 - j) {
        const p = Math.min(1 - 1e-9, Math.max(1e-9, od[j] * Z[j + 1][r - 1] / Z[j][r])); const e = -Math.log2(b ? p : 1 - p); bits += e; if (lv) lv[d * 2 + 1] += e;
        if (train == 'cond' || train == 'both') { const err = b - p; for (let f = 0; f < nL; f++) lw[d * nL + f] += err * X[j][f] / lr; }
      }
      r -= b;
    }
    if (train == 'ind' || train == 'both') for (let j = 0; j < 26; j++) { const p = od[j] / (1 + od[j]), err = ch[j] - p; for (let f = 0; f < nL; f++) lw[d * nL + f] += err * X[j][f] / lr; }
    for (let j = 0; j < 26; j++) for (let f = 0; f < nL; f++) { const k = KL[j][f] + ch[j]; cnt.set(k, get(k) + inc); }
  }
  return bits / Math.log2(141);
}
module.exports = { cost };
if (require.main === module) {
  // letter feats: flag-0 members of the current T set; count feats: a few prefix patterns
  const T = [0, 44, 49, 178, 2, 53, 66, 8, 41, 212, 80, 1, 152, 74, 89, 242, 5, 82, 161, 181, 122, 121, 164, 86];
  const LF = [...new Set(T.map(v => v % 81))]; console.log('LF', LF.map(v => v.toString(3)));
  const CF = [80, 79, 78, 0, 26, 8, 2, 72];
  for (const train of ['cond', 'ind']) { const lv = Array(10).fill(0); console.time(train); const c = cost(LF, CF, { train, lv }); console.timeEnd(train); console.log(train, c.toFixed(1), lv.map(x => (x / 7.14).toFixed(0)).join(' ')); }
}
