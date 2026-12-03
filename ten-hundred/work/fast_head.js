const fs = require('fs');
const sb = require('/working_dir/c_7154b2c5e39c6fad/artifacts/file_generation/ttl=63d/intermediate/golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/build/sb.js');
const {W} = sb;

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

// Fast check of first few weights + full build for (B, R0, i0, levExpr)
const orig = fs.readFileSync('entry.tmpl.js', 'utf8').trim();
const P0 = sb.parse(orig);
const D0 = sb.dump(P0);
const opt0 = sb.optimize(D0, P0, {full:1, passes:6, iters:300, pair:1});

function tryConfig(B, R0, i0, levExpr, permOrders='[t=1,2,3,5]', swapSU=false) {
  const off = B - 127;
  let tmpl = orig
    .replace('R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141',
             `R*=B=${B},h=h/B|0||(F+0).charCodeAt(i++)+${off},X=X*B+--h%B`)
    .replace('m/7-.5', levExpr)
    .replace('[t=1,2,3,5]', permOrders);
  if (swapSU) tmpl = tmpl.replace('[s,u]', '[u,s]');
  if (i0 === 0) tmpl = tmpl.replace("F(X=h='',[R=i=3])", "F(X=h=i='',[R=1])");
  else if (i0 === 1) tmpl = tmpl.replace('R=i=3', 'R=i=1');
  else if (i0 === 2) tmpl = tmpl.replace('R=i=3', 'R=i=2');

  const norm = tmpl.replace(/R<\de\d&&\(R\*=B=\d+,h=h\/B\|0\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+\d+,X=X\*B\+--h%B\)/,
                            'R<9e6&&(R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141)');
  const P = sb.parse(norm);
  const D = sb.dump(P);

  // Map optimal levels from P0 (m/7-.5) to new levExpr
  const L = [...Array(P.nl)].map((_, i) => P.lev(i));
  const baseLv = {};
  for (const k of D.keys) {
    const w0 = P0.lev(opt0.levels[k]);
    let bestI = 0;
    for (let i = 1; i < L.length; i++) if (Math.abs(L[i] - w0) < Math.abs(L[bestI] - w0)) bestI = i;
    baseLv[k] = bestI;
  }

  let g = tmpl.replace(/\|\|\(R>>=(\d),m=X\/R\|0,X%=R,([^()]*)m([^()]*)\)/, (_, n, a, b) => '||' + a + '(X-(X%=R>>=' + n + '))/R' + b);
  const fStart = g.indexOf('(');
  const HEAD = g.slice(fStart + i0, g.indexOf('DATA'));
  const TAIL = g.slice(g.indexOf('DATA') + 4).slice(0, 24);
  const headDigits = [...HEAD].map(c => c.charCodeAt() + off - 1);

  const traced = norm.replace(sb.RN, 'EV.push(0)').replace(sb.WR, '(m=WT[m],EV.push(-1-m),' + levExpr + ')').replace(sb.DEC, '(b=!!T[I++],EV.push([b,++t]))');
  const Bn = BigInt(B);

  // Compute target interval [lo_frac, hi_frac) for HEAD with R0
  let loF = 0, hiF = 1 / R0;
  if (headDigits.length > 0) {
    let hv = 0, pw = 1;
    for (const d of headDigits) { hv = hv * B + d; pw *= B; }
    loF = hv / (R0 * pw);
    hiF = (hv + 1) / (R0 * pw);
  }

  // Find valid (q0,q1,q2,q3,q4,q5) that land in [loF, hiF)
  // On E0, first 4 weights are D.keys[0..3], then bit E0=0 (takes upper [p1, 1) where p1 = 1/(1 + 3^(2*sum(w0..3)))), then D.keys[4..7]!
  const cands = [];
  for (let q0 = 0; q0 < 8; q0++) {
    if ((q0 + 1) / 8 <= loF || q0 / 8 >= hiF) continue;
    for (let q1 = 0; q1 < 8; q1++) {
      const a1 = (q0 * 8 + q1) / 64, b1 = (q0 * 8 + q1 + 1) / 64;
      if (b1 <= loF || a1 >= hiF) continue;
      for (let q2 = 0; q2 < 8; q2++) {
        const a2 = (q0 * 64 + q1 * 8 + q2) / 512, b2 = a2 + 1/512;
        if (b2 <= loF || a2 >= hiF) continue;
        for (let q3 = 0; q3 < 8; q3++) {
          const a3 = (q0 * 512 + q1 * 64 + q2 * 8 + q3) / 4096, b3 = a3 + 1/4096;
          if (b3 <= loF || a3 >= hiF) continue;
          const sw = L[q0] + L[q1] + L[q2] + L[q3];
          const p1 = 1 / (1 + Math.pow(3, 2 * sw));
          // E0=0 takes [a3 + p1*(b3-a3), b3)
          const ea = a3 + p1 * (b3 - a3), eb = b3;
          if (eb <= loF || ea >= hiF) continue;
          for (let q4 = 0; q4 < 8; q4++) {
            const a4 = ea + (q4/8)*(eb - ea), b4 = ea + ((q4+1)/8)*(eb - ea);
            if (b4 <= loF || a4 >= hiF) continue;
            for (let q5 = 0; q5 < 8; q5++) {
              const a5 = a4 + (q5/8)*(b4 - a4), b5 = a4 + ((q5+1)/8)*(b4 - a4);
              if (b5 <= loF || a5 >= hiF) continue;
              const lv = {...baseLv};
              lv[D.keys[0]] = q0; lv[D.keys[1]] = q1; lv[D.keys[2]] = q2; lv[D.keys[3]] = q3;
              lv[D.keys[4]] = q4; lv[D.keys[5]] = q5;
              const w = D.keys.map(k => L[lv[k]]);
              const c = sb.cost(D, P, w);
              cands.push({c, lv, qs: [q0,q1,q2,q3,q4,q5]});
            }
          }
        }
      }
    }
  }
  cands.sort((a,b) => a.c - b.c);
  if (!cands.length) {
    console.log(`B=${B} R0=${R0} i0=${i0} ${levExpr} ${permOrders}: 0 interval cands`);
    return null;
  }

  const ths = ['9e6','8e6','7e6','6e6','5e6','4e6','3e6','2e6','1e7'];
  let best = null;
  for (const cand of cands.slice(0, 15)) {
    // Re-optimize remaining weights with first 6 fixed? First just test cand.lv!
    const EV = [], out = [];
    new Function('T','EV','WT','console','var I=0;'+traced)(P.bits, EV, cand.lv, {log: s => out.push(s)});
    for (const th of ths) {
      let R = R0, Lval = 0n, Dcnt = 0, ok = true;
      for (const e of EV) {
        if (e === 0) {
          if (R < +th) { R *= B; Lval *= Bn; Dcnt++; if (R >= 2**31) { ok = false; break; } }
        } else if (typeof e === 'number') {
          R >>= P.wb; if (R < 1) { ok = false; break; }
          Lval += BigInt((-1 - e) * R);
        } else {
          const y = R / e[1] | 0; if (y < 1 || y >= R) { ok = false; break; }
          if (e[0]) R = y; else { Lval += BigInt(y); R -= y; }
        }
      }
      if (!ok) continue;
      let hv = 0n;
      for (const d of headDigits) hv = hv * Bn + BigInt(d);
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
      if (!best || n < best.n) best = {n, th, payload: p, qs: cand.qs, c: cand.c};
    }
    if (best) break;
  }
  if (!best) {
    console.log(`B=${B} R0=${R0} i0=${i0} ${levExpr} ${permOrders}: ${cands.length} cands, none packed`);
    return null;
  }
  const prog = g.replace(/R<\de\d/, 'R<' + best.th).replace('DATA', () => best.payload);
  const got = [];
  new Function('console', prog)({log: s => got.push(s)});
  if (got.length !== W.length || new Set(got).size !== W.length || !got.every(w => W.includes(w))) throw 'SELF-CHECK FAILED!';
  const tot = Buffer.byteLength(prog);
  console.log(`SUCCESS B=${B} R0=${R0} i0=${i0} ${levExpr} ${permOrders}: TOTAL=${tot} (code=${tot-best.n} + payload=${best.n}, th=${best.th}, qs=${best.qs.join(',')})`);
  return {prog, tot};
}

const r1 = tryConfig(141, 1, 1, '.5-m/7', '[t=1,2,3,5]');
const r2 = tryConfig(141, 1, 1, '.5-m/7', '[t=1,2,5,3]');
const r3 = tryConfig(141, 1, 1, '.5-m/7', '[2,t=1,3,5]');
const r4 = tryConfig(141, 2, 2, 'm/7-.5', '[t=1,2,3,5]');
const r5 = tryConfig(142, 1, 1, '.5-m/7', '[t=1,2,3,5]');
const r6 = tryConfig(142, 3, 3, 'm/7-.5', '[t=1,2,3,5]');
