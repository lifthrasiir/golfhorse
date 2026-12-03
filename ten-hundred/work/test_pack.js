const fs = require('fs');
const sb = require('/working_dir/c_7154b2c5e39c6fad/artifacts/file_generation/ttl=63d/intermediate/golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/build/sb.js');
const {W} = sb;

function packBase(dg, B, off) {
  const cs = [];
  const dmin1 = off - 1;
  for (let j = dg.length - 1; j >= 0;) {
    const d = dg[j--];
    if (d >= dmin1) {
      cs.push(d - dmin1);
    } else {
      if (j < 0) return null;
      const c = B * d + dg[j--] + 128;
      if (c > 2047) return null;
      cs.push(c);
    }
  }
  return String.fromCharCode(...cs.reverse());
}

function buildCustom(tmpl, {B=141, R0=3, i0=3, levelsOverride=null, thList=null, verbose=false} = {}) {
  const off = B - 127;
  const rnRe = /R<\de\d&&\([^)]+\([^)]+\)[^)]+\)/; // Wait: use exact match
  const norm = tmpl.replace(/R<\de\d&&\(R\*=B=\d+,h=h\/B\|0\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+\d+,X=X\*B\+--h%B\)/, 'R<9e6&&(R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141)');
  const P = sb.parse(norm);
  const D = sb.dump(P);
  const r = levelsOverride ? {levels: levelsOverride} : sb.optimize(D, P, {full:1, passes:8, iters:400, pair:1});
  const Bn = BigInt(B);
  const levExpr = norm.match(sb.WR)[2];
  const traced = norm.replace(sb.RN, 'EV.push(0)').replace(sb.WR, '(m=WT[m],EV.push(-1-m),' + levExpr + ')').replace(sb.DEC, '(b=!!T[I++],EV.push([b,++t]))');

  let g = tmpl.replace(/\|\|\(R>>=(\d),m=X\/R\|0,X%=R,([^()]*)m([^()]*)\)/, (_, n, a, b) => '||' + a + '(X-(X%=R>>=' + n + '))/R' + b);
  // F+0 starts at g.indexOf('(')
  const fStart = g.indexOf('(');
  const HEAD = g.slice(fStart + i0, g.indexOf('DATA'));
  const TAIL = g.slice(g.indexOf('DATA') + 4).slice(0, 24);
  const headDigits = [...HEAD].map(c => c.charCodeAt() + off - 1);

  const EV = [], out = [];
  new Function('T','EV','WT','console','var I=0;'+traced)(P.bits, EV, r.levels, {log: s => out.push(s)});
  if (out.length !== W.length) throw 'mismatch';

  const ths = thList || ['9e6','8e6','7e6','6e6','5e6','4e6','3e6','2e6','1e7'];
  let best = null;
  for (const th of ths) {
    let R = R0, L = 0n, Dcnt = 0, ok = true;
    for (const e of EV) {
      if (e === 0) {
        if (R < +th) { R *= B; L *= Bn; Dcnt++; if (R >= 2**31) { ok = false; break; } }
      } else if (typeof e === 'number') {
        R >>= P.wb; if (R < 1) { ok = false; break; }
        L += BigInt((-1 - e) * R);
      } else {
        const y = R / e[1] | 0; if (y < 1 || y >= R) { ok = false; break; }
        if (e[0]) R = y; else { L += BigInt(y); R -= y; }
      }
    }
    if (!ok) continue;
    let hv = 0n;
    for (const d of headDigits) hv = hv * Bn + BigInt(d);
    const scale = Bn ** BigInt(Dcnt - headDigits.length);
    const lo = hv * scale, hi = (hv + 1n) * scale;
    const intLo = L > lo ? L : lo;
    const intHi = (L + BigInt(R)) < hi ? (L + BigInt(R)) : hi;
    if (intLo >= intHi) {
      if (verbose) console.log(`  th=${th}: interval miss (L/B^D=${Number(L*1000000n/(Bn**BigInt(Dcnt)))/1e6}, target=${Number(lo*1000000n/(Bn**BigInt(Dcnt)))/1e6})`);
      continue;
    }

    let V = null, tl = 0;
    for (tl = Math.min(TAIL.length, Dcnt - headDigits.length); tl >= 0; tl--) {
      let tv = 0n;
      for (const c of TAIL.slice(0, tl)) tv = tv * Bn + BigInt(c.charCodeAt() + off - 1);
      const M = Bn ** BigInt(tl);
      const cand = intLo + (((tv - intLo) % M) + M) % M;
      if (cand < intHi) { V = cand; break; }
    }
    if (V === null) continue;
    const dg = [];
    let tmp = V;
    for (let j = 0; j < Dcnt; j++) { dg.push(Number(tmp % Bn)); tmp /= Bn; }
    dg.reverse();
    const payloadDg = dg.slice(headDigits.length, Dcnt - tl);
    const p = packBase(payloadDg, B, off);
    if (!p || p.includes('*/') || p.endsWith('*')) {
      if (verbose) console.log(`  th=${th}: packBase=${p?'*/':'null'}`);
      continue;
    }
    const n = Buffer.byteLength(p);
    if (!best || n < best.n) best = {n, th, payload: p};
  }
  if (!best) return null;
  const prog = g.replace(/R<\de\d/, 'R<' + best.th).replace('DATA', () => best.payload);
  const got = [];
  new Function('console', prog)({log: s => got.push(s)});
  if (got.length !== W.length || new Set(got).size !== W.length || !got.every(w => W.includes(w))) {
    throw 'SELF-CHECK FAILED!';
  }
  return {prog, total: Buffer.byteLength(prog), payload: best.n, code: Buffer.byteLength(prog) - best.n, th: best.th, D, P, r};
}

const orig = fs.readFileSync('entry.tmpl.js', 'utf8').trim();
const t141 = orig.replace('R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141', 'R*=B=141,h=h/B|0||(F+0).charCodeAt(i++)+14,X=X*B+--h%B');
const t142 = orig.replace('R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141', 'R*=B=142,h=h/B|0||(F+0).charCodeAt(i++)+15,X=X*B+--h%B');

let res = buildCustom(t141, {B:141, R0:3, i0:3});
console.log('B=141 R=i=3:', res ? `${res.total} (code ${res.code} + payload ${res.payload}, th=${res.th})` : 'FAIL');

// Now test R=i=1 (HEAD = "/*") with B=141:
// We need first 5 weights (actually first 4 weights + E0=0 + 5th weight) to land in [60/141 + 55/141^2, +1/141^2) = [0.428298, 0.428349)
// Wait: let's see what the first 6 events are!
// E0: decodes weights [0,1,2,3], then bit E0=0 (which takes the UPPER part of the interval!).
// Let's compute the exact target levels for R=i=1!
const t141_i1 = t141.replace('R=i=3', 'R=i=1');
const P = sb.parse(orig);
const D = sb.dump(P);
const opt = sb.optimize(D, P, {full:1, passes:8, iters:400, pair:1});
const Lvals = [...Array(P.nl)].map((_,i) => P.lev(i));
console.log('Optimal levels for first 8 keys:', D.keys.slice(0,8).map(k => opt.levels[k]));

// With R=i=1, the first 4 weights are levels q0,q1,q2,q3 (12 bits = 4096 bins).
// 0.42829837 * 4096 = 1754.31, 0.42834867 * 4096 = 1754.52!
// 1754 = 3*512 + 3*64 + 3*8 + 2 -> q0=3, q1=3, q2=3, q3=2!
// Then after E0=0 (with p(1) ≈ 0.5, so E0=0 takes [0.5, 1.0) of bin 1754, wait: 1754.31 to 1754.52 overlaps 1754.5!).
// Let's test setting q0=3, q1=3, q2=3, q3=2 and varying q4..q7!
const lv1 = {...opt.levels};
lv1[D.keys[0]] = 3; lv1[D.keys[1]] = 3; lv1[D.keys[2]] = 3; lv1[D.keys[3]] = 2;
for (let q4 = 0; q4 < 8; q4++) {
  for (let q5 = 0; q5 < 8; q5++) {
    lv1[D.keys[4]] = q4; lv1[D.keys[5]] = q5;
    const r1 = buildCustom(t141_i1, {B:141, R0:1, i0:1, levelsOverride: lv1});
    if (r1) {
      console.log(`B=141 R=i=1 (q4=${q4},q5=${q5}): ${r1.total} (code ${r1.code} + payload ${r1.payload}, th=${r1.th})`);
      break;
    }
  }
}
