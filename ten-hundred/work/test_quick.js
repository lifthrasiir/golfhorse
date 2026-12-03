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

function testBuild(tmpl, B, R0, i0, opt) {
  const off = B - 127;
  const rnRe = /R<\de\d&&\(R\*=B=\d+,h=h\/B\|0\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+\d+,X=X\*B\+--h%B\)/;
  const norm = tmpl.replace(rnRe, 'R<9e6&&(R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141)');
  const r = sb.evalT(norm, opt || {full:1, passes:8, iters:400, pair:1});
  const P = r.P;
  const Bn = BigInt(B);
  const levExpr = norm.match(sb.WR)[2];
  const traced = norm.replace(sb.RN, 'EV.push(0)').replace(sb.WR, '(m=WT[m],EV.push(-1-m),' + levExpr + ')').replace(sb.DEC, '(b=!!T[I++],EV.push([b,++t]))');

  let g = tmpl.replace(/\|\|\(R>>=(\d),m=X\/R\|0,X%=R,([^()]*)m([^()]*)\)/, (_, n, a, b) => '||' + a + '(X-(X%=R>>=' + n + '))/R' + b);
  const HEAD = g.slice(i0, g.indexOf('DATA'));
  const TAIL = g.slice(g.indexOf('DATA') + 4).slice(0, 24);
  const headDigits = [...HEAD].map(c => c.charCodeAt() + off - 1);

  function tryLv(LV, thList) {
    const EV = [], out = [];
    new Function('T','EV','WT','console','var I=0;'+traced)(P.bits, EV, LV, {log: s => out.push(s)});
    if (out.length !== W.length) throw 'mismatch';
    let best = null;
    for (const th of thList) {
      let R = R0, L = 0n, D = 0;
      let ok = true;
      for (const e of EV) {
        if (e === 0) {
          if (R < +th) { R *= B; L *= Bn; D++; if (R >= 2**31) { ok = false; break; } }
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
      const scale = Bn ** BigInt(D - headDigits.length);
      const lo = hv * scale, hi = (hv + 1n) * scale;
      const intLo = L > lo ? L : lo;
      const intHi = (L + BigInt(R)) < hi ? (L + BigInt(R)) : hi;
      if (intLo >= intHi) continue;

      let V = null, tl = 0;
      for (tl = Math.min(TAIL.length, D - headDigits.length); tl >= 0; tl--) {
        let tv = 0n;
        for (const c of TAIL.slice(0, tl)) tv = tv * Bn + BigInt(c.charCodeAt() + off - 1);
        const M = Bn ** BigInt(tl);
        const cand = intLo + (((tv - intLo) % M) + M) % M;
        if (cand < intHi) { V = cand; break; }
      }
      if (V === null) continue;
      const dg = [];
      let tmp = V;
      for (let j = 0; j < D; j++) { dg.push(Number(tmp % Bn)); tmp /= Bn; }
      dg.reverse();
      const payloadDg = dg.slice(headDigits.length, D - tl);
      const p = packBase(payloadDg, B, off);
      if (!p || p.includes('*/') || p.endsWith('*')) continue;
      const n = Buffer.byteLength(p);
      if (!best || n < best.n) best = {n, th, payload: p};
    }
    return best;
  }

  const thList = ['9e6','8e6','7e6','6e6','5e6','4e6','3e6','2e6','1e7'];
  let best = tryLv(r.levels, thList);
  if (best) {
    const prog = g.replace(/R<\de\d/, 'R<' + best.th).replace('DATA', () => best.payload);
    const got = [];
    new Function('console', prog)({log: s => got.push(s)});
    if (got.length !== W.length || new Set(got).size !== W.length || !got.every(w => W.includes(w))) {
      console.log('SELF-CHECK FAILED!');
      return null;
    }
    console.log(`B=${B} R0=${R0} i0=${i0}: total=${Buffer.byteLength(prog)} (code=${Buffer.byteLength(prog)-best.n}, payload=${best.n}, th=${best.th})`);
    return {prog, total: Buffer.byteLength(prog), payload: best.n, code: Buffer.byteLength(prog)-best.n};
  } else {
    console.log(`B=${B} R0=${R0} i0=${i0}: no encoding with default levels`);
    return null;
  }
}

const orig = fs.readFileSync('entry.tmpl.js', 'utf8').trim();
const withB141 = orig.replace('R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141', 'R*=B=141,h=h/B|0||(F+0).charCodeAt(i++)+14,X=X*B+--h%B');
const withB142 = orig.replace('R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141', 'R*=B=142,h=h/B|0||(F+0).charCodeAt(i++)+15,X=X*B+--h%B');

testBuild(withB141, 141, 3, 3);
testBuild(withB142, 142, 3, 3);
