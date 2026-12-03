const fs = require('fs');
const sb = require('/working_dir/c_7154b2c5e39c6fad/artifacts/file_generation/ttl=63d/intermediate/golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/build/sb.js');
const {W} = sb;

// Check byte length of our best_142_3_3_1869.js code part first
const b1869 = fs.readFileSync('best_142_3_3_1869.js', 'utf8');
const bi = b1869.indexOf('/*'), bj = b1869.indexOf('*/');
console.log('best_142_3_3_1869 code:', Buffer.byteLength(b1869.slice(0, bi+2) + b1869.slice(bj)), 'payload:', Buffer.byteLength(b1869.slice(bi+2, bj)));
console.log('code after */:', b1869.slice(bj));

function packBase(dg, B, off) {
  const cs = [];
  const dmin1 = off - 1;
  for (let j = dg.length - 1; j >= 0;) {
    const d = dg[j--];
    if (d >= dmin1) cs.push(d - dmin1);
    else {
      if (j < 0) return null;
      const c = B * d + dg[j--] + 128;
      if (c > 2047) return null;
      cs.push(c);
    }
  }
  return String.fromCharCode(...cs.reverse());
}

const orig = fs.readFileSync('/working_dir/c_7154b2c5e39c6fad/artifacts/file_generation/ttl=63d/intermediate/golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/entry.tmpl.js', 'utf8').trim();

// Exact integer branch-and-bound over first 6 weights to match HEAD for any (B, R0, i0, levExpr, th)!
function solveExactHead(B, R0, i0, levExpr, permOrders='[t=1,2,3,5]') {
  const off = B - 127;
  let tmpl = orig
    .replace('R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141',
             `R*=B=${B},h=h/B|0||(F+0).charCodeAt(i++)+${off},X=X*B+--h%B`)
    .replace('[K/0,j,v<s,!v[j]]', 'K/0+[j,v<s,!v[j]]')
    .replace('m/7-.5', levExpr)
    .replace('[t=1,2,3,5]', permOrders);
  if (i0 === 1) tmpl = tmpl.replace('R=i=3', 'R=i=1');
  if (i0 === 0) tmpl = tmpl.replace("F(X=h='',[R=i=3])", "F(X=h=i='',[R=1])");

  const norm = tmpl.replace(/R<\de\d&&\(R\*=B=\d+,h=h\/B\|0\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+\d+,X=X\*B\+--h%B\)/,
                            'R<9e6&&(R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141)');
  const P = sb.parse(norm);
  const D = sb.dump(P);
  const opt = sb.optimize(D, P, {full:1, passes:6, iters:300, pair:1});
  const Lvals = [...Array(P.nl)].map((_, i) => P.lev(i));

  let g = tmpl.replace(/\|\|\(R>>=(\d),m=X\/R\|0,X%=R,([^()]*)m([^()]*)\)/, (_, n, a, b) => '||' + a + '(X-(X%=R>>=' + n + '))/R' + b);
  const fStart = g.indexOf('(');
  const HEAD = g.slice(fStart + i0, g.indexOf('DATA'));
  const TAIL = g.slice(g.indexOf('DATA') + 4).slice(0, 24);
  const headDigits = [...HEAD].map(c => c.charCodeAt() + off - 1);
  const Bn = BigInt(B);
  let hv = 0n;
  for (const d of headDigits) hv = hv * Bn + BigInt(d);

  const traced = norm.replace(sb.RN, 'EV.push(0)').replace(sb.WR, '(m=WT[m],EV.push(-1-m),' + levExpr + ')').replace(sb.DEC, '(b=!!T[I++],EV.push([b,++t]))');

  // Exact integer search on first 18 EVs (which cover weights 0..3, bit E0=0, weights 4..7)!
  // Structure of first 18 EVs:
  // 0 (RN), w0, 0, 0, w1, 0, 0, w2, 0, 0, w3, 0, E0(bit=0, t=1+3^(2*(w0+w1+w2+w3))), 0, w4, 0, 0, w5, 0, 0, w6, 0, 0, w7
  const ths = ['9e6','8e6','7e6','6e6','5e6','4e6','3e6','2e6','1e7'];

  function overlap(Lval, R, Dcnt) {
    if (Dcnt < headDigits.length) {
      // scale up Lval, R
      const s = Bn ** BigInt(headDigits.length - Dcnt);
      const lo = Lval * s, hi = (Lval + BigInt(R)) * s;
      return hi > hv && lo < hv + 1n;
    } else {
      const s = Bn ** BigInt(Dcnt - headDigits.length);
      const lo = hv * s, hi = (hv + 1n) * s;
      return (Lval + BigInt(R)) > lo && Lval < hi;
    }
  }

  let bestGlobal = null;
  for (const th of ths) {
    const TH = +th;
    const rn = (R, Lval, Dcnt) => {
      if (R < TH) { R *= B; Lval *= Bn; Dcnt++; if (R >= 2**31) return null; }
      return [R, Lval, Dcnt];
    };
    const hits = [];
    // DFS over q0..q5 (or q0..q7 for i0=0)
    const maxQ = (i0 === 0) ? 7 : 5;
    function dfsQ(idx, R, Lval, Dcnt, qs) {
      // Before weight idx, how many RNs happen?
      // idx=0: 1 RN; idx=1,2,3: 2 RNs; after idx=3: 1 RN + E0=0 + 1 RN; idx=5,6,7: 2 RNs
      let st = [R, Lval, Dcnt];
      if (idx === 0) { st = rn(...st); if (!st) return; }
      else if (idx === 4) {
        st = rn(...st); if (!st) return;
        // E0 = 0
        const sw = Lvals[qs[0]] + Lvals[qs[1]] + Lvals[qs[2]] + Lvals[qs[3]];
        const t = 1 + Math.pow(3, 2 * sw);
        const y = st[0] / t | 0;
        if (y < 1 || y >= st[0]) return;
        st[1] += BigInt(y); st[0] -= y;
        if (!overlap(st[1], st[0], st[2])) return;
        st = rn(...st); if (!st) return;
      } else {
        st = rn(...st); if (!st) return;
        st = rn(...st); if (!st) return;
      }
      const nR = st[0] >> P.wb;
      if (nR < 1) return;
      for (let q = 0; q < 8; q++) {
        const nL = st[1] + BigInt(q * nR);
        if (!overlap(nL, nR, st[2])) continue;
        qs.push(q);
        if (idx === maxQ) {
          // Score this hit
          const lv = {...opt.levels};
          for (let k = 0; k <= maxQ; k++) lv[D.keys[k]] = qs[k];
          const w = D.keys.map(k => Lvals[lv[k]]);
          hits.push({c: sb.cost(D, P, w), qs: [...qs], lv});
        } else {
          dfsQ(idx + 1, nR, nL, st[2], qs);
        }
        qs.pop();
      }
    }
    dfsQ(0, R0, 0n, 0, []);
    hits.sort((a,b) => a.c - b.c);
    for (const h of hits.slice(0, 8)) {
      // Re-optimize unconstrained weights (k > maxQ) with 2 passes
      const lv = {...h.lv};
      const wq = D.keys.map(k => Lvals[lv[k]]);
      let bc = sb.cost(D, P, wq);
      for (let pass = 0; pass < 2; pass++) {
        for (let k = maxQ + 1; k < D.keys.length; k++) {
          const oq = lv[D.keys[k]];
          for (const d of [-1, 1]) {
            const ni = oq + d; if (ni < 0 || ni >= Lvals.length) continue;
            wq[k] = Lvals[ni]; const cc = sb.cost(D, P, wq);
            if (cc < bc - 1e-9) { bc = cc; lv[D.keys[k]] = ni; break; }
            else wq[k] = Lvals[lv[D.keys[k]]];
          }
        }
      }
      const EV = [];
      new Function('T','EV','WT','console','var I=0;'+traced)(P.bits, EV, lv, {log(){}});
      let R = R0, Lval = 0n, Dcnt = 0, ok = true;
      for (const e of EV) {
        if (e === 0) {
          if (R < TH) { R *= B; Lval *= Bn; Dcnt++; if (R >= 2**31) { ok = false; break; } }
        } else if (typeof e === 'number') {
          R >>= P.wb; if (R < 1) { ok = false; break; }
          Lval += BigInt((-1 - e) * R);
        } else {
          const y = R / e[1] | 0; if (y < 1 || y >= R) { ok = false; break; }
          if (e[0]) R = y; else { Lval += BigInt(y); R -= y; }
        }
      }
      if (!ok) continue;
      const scale = Bn ** BigInt(Dcnt - headDigits.length);
      const lo = hv * scale, hi = (hv + 1n) * scale;
      const intLo = Lval > lo ? Lval : lo;
      const intHi = (Lval + BigInt(R)) < hi ? (Lval + BigInt(R)) : hi;
      if (intLo >= intHi) continue;
      let V = null, tl = 0;
      for (tl = Math.min(TAIL.length, Dcnt - headDigits.length); tl >= 0; tl--) {
        let tv = 0n;
        for (const c of TAIL.slice(0, tl)) tv = tv * Bn + BigInt(c.charCodeAt() + off - 1);
        const M = Bn ** BigInt(tl);
        const cv = intLo + (((tv - intLo) % M) + M) % M;
        if (cv < intHi) { V = cv; break; }
      }
      if (V === null) continue;
      const dg = []; let tmp = V;
      for (let j = 0; j < Dcnt; j++) { dg.push(Number(tmp % Bn)); tmp /= Bn; }
      dg.reverse();
      const p = packBase(dg.slice(headDigits.length, Dcnt - tl), B, off);
      if (!p || p.includes('*/') || p.endsWith('*')) continue;
      const n = Buffer.byteLength(p);
      if (!bestGlobal || n < bestGlobal.n) bestGlobal = {n, th, payload: p, qs: h.qs};
    }
  }
  if (!bestGlobal) {
    console.log(`FAIL B=${B} R0=${R0} i0=${i0} ${levExpr}`);
    return null;
  }
  const prog = g.replace(/R<\de\d/, 'R<' + bestGlobal.th).replace('DATA', () => bestGlobal.payload);
  const got = [];
  new Function('console', prog)({log: s => got.push(s)});
  if (got.length !== W.length || new Set(got).size !== W.length || !got.every(w => W.includes(w))) throw 'SELF-CHECK FAILED!';
  const tot = Buffer.byteLength(prog);
  console.log(`>>> VERIFIED B=${B} R0=${R0} i0=${i0} ${levExpr}: TOTAL=${tot} (code=${tot-bestGlobal.n} + payload=${bestGlobal.n}, th=${bestGlobal.th}, qs=${bestGlobal.qs})`);
  fs.writeFileSync(`best_${B}_${R0}_${i0}_${tot}.js`, prog);
  return {prog, tot};
}

solveExactHead(141, 1, 1, 'm/7-.5');
solveExactHead(141, 1, 1, '.5-m/7');
solveExactHead(142, 1, 1, 'm/7-.5');
solveExactHead(142, 1, 1, '.5-m/7');
solveExactHead(141, 1, 0, 'm/7-.5');
solveExactHead(142, 1, 0, 'm/7-.5');
