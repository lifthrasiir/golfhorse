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

const orig = fs.readFileSync('/working_dir/c_7154b2c5e39c6fad/artifacts/file_generation/ttl=63d/intermediate/golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/entry.tmpl.js', 'utf8').trim();

// Apply our -1 byte weight key golf + B=142 + R=i=1 + .5-m/7
function solveHead(B, R0, i0, levExpr) {
  const off = B - 127;
  let tmpl = orig
    .replace('R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141',
             `R*=B=${B},h=h/B|0||(F+0).charCodeAt(i++)+${off},X=X*B+--h%B`)
    .replace('[K/0,j,v<s,!v[j]]', 'K/0+[j,v<s,!v[j]]')
    .replace('m/7-.5', levExpr);
  if (i0 === 1) tmpl = tmpl.replace('R=i=3', 'R=i=1');
  if (i0 === 0) tmpl = tmpl.replace("F(X=h='',[R=i=3])", "F(X=h=i='',[R=1])");

  const norm = tmpl.replace(/R<\de\d&&\(R\*=B=\d+,h=h\/B\|0\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+\d+,X=X\*B\+--h%B\)/,
                            'R<9e6&&(R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141)');
  const P = sb.parse(norm);
  const D = sb.dump(P);
  const opt = sb.optimize(D, P, {full:1, passes:6, iters:300, pair:1});
  const L = [...Array(P.nl)].map((_, i) => P.lev(i));

  let g = tmpl.replace(/\|\|\(R>>=(\d),m=X\/R\|0,X%=R,([^()]*)m([^()]*)\)/, (_, n, a, b) => '||' + a + '(X-(X%=R>>=' + n + '))/R' + b);
  const fStart = g.indexOf('(');
  const HEAD = g.slice(fStart + i0, g.indexOf('DATA'));
  const TAIL = g.slice(g.indexOf('DATA') + 4).slice(0, 24);
  const headDigits = [...HEAD].map(c => c.charCodeAt() + off - 1);
  console.log(`\n=== B=${B} R0=${R0} i0=${i0} HEAD="${HEAD}" headDigits=[${headDigits}] lev=${levExpr} ===`);

  const traced = norm.replace(sb.RN, 'EV.push(0)').replace(sb.WR, '(m=WT[m],EV.push(-1-m),' + levExpr + ')').replace(sb.DEC, '(b=!!T[I++],EV.push([b,++t]))');
  const Bn = BigInt(B);

  // Let's trace the EXACT first 15 events of EV to see the exact R, L progression!
  const EV0 = [];
  new Function('T','EV','WT','console','var I=0;'+traced)(P.bits, EV0, opt.levels, {log(){}});
  console.log('First 18 EVs:', EV0.slice(0, 18));

  // Search over (q0, q1, q2, q3, q4, q5) using EXACT integer arithmetic of the first 20 EVs!
  // Note: weights in EV0: first 4 weights are D.keys[0..3], then E0=0, then D.keys[4..7]!
  let hv = 0n;
  for (const d of headDigits) hv = hv * Bn + BigInt(d);

  function checkExactPrefix(lv, th) {
    // Only need to run until Dcnt >= headDigits.length + 3!
    let R = R0, Lval = 0n, Dcnt = 0;
    const EV = [];
    // Fast inline simulation of first 2 decisions (E0 and L0)!
    // Actually let's just run traced for first 30 events? No, full traced takes 15ms!
    new Function('T','EV','WT','console','var I=0;'+traced)(P.bits, EV, lv, {log(){}});
    for (const e of EV) {
      if (e === 0) {
        if (R < +th) { R *= B; Lval *= Bn; Dcnt++; if (R >= 2**31) return {err:'overflow'}; }
      } else if (typeof e === 'number') {
        R >>= P.wb; if (R < 1) return {err:'R<1'};
        Lval += BigInt((-1 - e) * R);
      } else {
        const y = R / e[1] | 0; if (y < 1 || y >= R) return {err:'y'};
        if (e[0]) R = y; else { Lval += BigInt(y); R -= y; }
      }
    }
    const scale = Bn ** BigInt(Dcnt - headDigits.length);
    const lo = hv * scale, hi = (hv + 1n) * scale;
    const intLo = Lval > lo ? Lval : lo;
    const intHi = (Lval + BigInt(R)) < hi ? (Lval + BigInt(R)) : hi;
    if (intLo >= intHi) return {err:'miss', Lfrac: Number(Lval*1000000n/(Bn**BigInt(Dcnt)))/1e6, target: Number(lo*1000000n/(Bn**BigInt(Dcnt)))/1e6};
    let V = null, tl = 0;
    for (tl = Math.min(TAIL.length, Dcnt - headDigits.length); tl >= 0; tl--) {
      let tv = 0n;
      for (const c of TAIL.slice(0, tl)) tv = tv * Bn + BigInt(c.charCodeAt() + off - 1);
      const M = Bn ** BigInt(tl);
      const cv = intLo + (((tv - intLo) % M) + M) % M;
      if (cv < intHi) { V = cv; break; }
    }
    if (V === null) return {err:'tail'};
    const dg = []; let tmp = V;
    for (let j = 0; j < Dcnt; j++) { dg.push(Number(tmp % Bn)); tmp /= Bn; }
    dg.reverse();
    const p = packBase(dg.slice(headDigits.length, Dcnt - tl), B, off);
    if (!p) return {err:'packBase', d_first: dg[headDigits.length]};
    if (p.includes('*/') || p.endsWith('*')) return {err:'comment'};
    return {ok: true, payload: p, n: Buffer.byteLength(p), th};
  }

  // Find exact matching (q0..q5) by simulating exact integer R, L for E0 + L0!
  let loF = Number(hv) / (R0 * Math.pow(B, headDigits.length));
  let hiF = Number(hv + 1n) / (R0 * Math.pow(B, headDigits.length));
  console.log(`Target frac: [${loF.toFixed(7)}, ${hiF.toFixed(7)})`);

  // Enumerate q0..q5 matching [loF, hiF)
  const hits = [];
  for (let q0 = 0; q0 < 8; q0++) {
    if ((q0+1)/8 <= loF || q0/8 >= hiF) continue;
    for (let q1 = 0; q1 < 8; q1++) {
      const a1=(q0*8+q1)/64, b1=a1+1/64; if (b1<=loF||a1>=hiF) continue;
      for (let q2 = 0; q2 < 8; q2++) {
        const a2=(q0*64+q1*8+q2)/512, b2=a2+1/512; if (b2<=loF||a2>=hiF) continue;
        for (let q3 = 0; q3 < 8; q3++) {
          const a3=(q0*512+q1*64+q2*8+q3)/4096, b3=a3+1/4096; if (b3<=loF||a3>=hiF) continue;
          const sw = L[q0]+L[q1]+L[q2]+L[q3];
          const p1 = 1/(1+Math.pow(3, 2*sw));
          const ea = a3 + p1*(b3-a3), eb = b3;
          if (eb<=loF||ea>=hiF) continue;
          for (let q4 = 0; q4 < 8; q4++) {
            const a4=ea+(q4/8)*(eb-ea), b4=ea+((q4+1)/8)*(eb-ea); if (b4<=loF||a4>=hiF) continue;
            for (let q5 = 0; q5 < 8; q5++) {
              const a5=a4+(q5/8)*(b4-a4), b5=a4+((q5+1)/8)*(b4-a4); if (b5<=loF||a5>=hiF) continue;
              const lv = {...opt.levels};
              lv[D.keys[0]]=q0; lv[D.keys[1]]=q1; lv[D.keys[2]]=q2; lv[D.keys[3]]=q3;
              lv[D.keys[4]]=q4; lv[D.keys[5]]=q5;
              const w = D.keys.map(k => L[lv[k]]);
              hits.push({c: sb.cost(D, P, w), lv, qs:[q0,q1,q2,q3,q4,q5]});
            }
          }
        }
      }
    }
  }
  hits.sort((a,b) => a.c - b.c);
  console.log(`Found ${hits.length} hits, best cost ${(hits[0]?.c*7/Math.log2(B)).toFixed(2)} vs opt ${(opt.data*7/Math.log2(B)).toFixed(2)}`);

  const ths = ['9e6','8e6','7e6','6e6','5e6','4e6','3e6','2e6','1e7'];
  let best = null;
  for (let hi = 0; hi < Math.min(20, hits.length); hi++) {
    const h = hits[hi];
    // Re-optimize the OTHER weights (keys 6..44) via 2 passes of coordinate descent!
    const lv = {...h.lv};
    const wq = D.keys.map(k => L[lv[k]]);
    let bc = sb.cost(D, P, wq);
    for (let pass = 0; pass < 2; pass++) {
      for (let k = 6; k < D.keys.length; k++) {
        const oq = lv[D.keys[k]];
        for (const d of [-1, 1]) {
          const ni = oq + d; if (ni < 0 || ni >= L.length) continue;
          wq[k] = L[ni]; const cc = sb.cost(D, P, wq);
          if (cc < bc - 1e-9) { bc = cc; lv[D.keys[k]] = ni; break; }
          else wq[k] = L[lv[D.keys[k]]];
        }
      }
    }
    for (const th of ths) {
      const res = checkExactPrefix(lv, th);
      if (hi === 0 && th === '8e6') console.log('  diag hit0 th=8e6:', res.ok ? `OK n=${res.n}` : res);
      if (res.ok && (!best || res.n < best.n)) {
        best = {...res, qs: h.qs};
      }
    }
    if (best) break;
  }
  if (best) {
    const prog = g.replace(/R<\de\d/, 'R<' + best.th).replace('DATA', () => best.payload);
    const got = [];
    new Function('console', prog)({log: s => got.push(s)});
    if (got.length !== W.length || new Set(got).size !== W.length || !got.every(w => W.includes(w))) throw 'SELF-CHECK FAILED!';
    const tot = Buffer.byteLength(prog);
    console.log(`>>> VERIFIED TOTAL=${tot} (code=${tot-best.n} + payload=${best.n}, th=${best.th}, qs=${best.qs})`);
    fs.writeFileSync(`best_${B}_${R0}_${i0}_${tot}.js`, prog);
  }
}

solveHead(141, 1, 1, '.5-m/7');
solveHead(142, 1, 1, '.5-m/7');
solveHead(142, 3, 3, 'm/7-.5');
