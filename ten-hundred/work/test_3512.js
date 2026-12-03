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

function runSearch(B, R0, i0, levExpr, ordArrStr, ordStr='oeiauyrlhntspgwcmdkfbvzxjq', maxTries=600) {
  const off = B - 127;
  let tmpl = orig
    .replace('R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141',
             `R*=B=${B},h=h/B|0||(F+0).charCodeAt(i++)+${off},X=X*B+--h%B`)
    .replace('m/7-.5', levExpr)
    .replace('[t=1,2,3,5]', ordArrStr)
    .replace('R=i=3', `R=i=${i0}`)
    .replace('oeiauyrlhntspgwcmdkfbvzxjq', ordStr);

  const norm = tmpl.replace(/R<\de\d&&\(R\*=B=\d+,h=h\/B\|0\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+\d+,X=X\*B\+--h%B\)/,
                            'R<9e6&&(R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141)');
  const P = sb.parse(norm);
  const D = sb.dump(P);
  const opt = sb.optimize(D, P, {full:1, passes:8, iters:400, pair:1});
  const Lvals = [...Array(P.nl)].map((_, i) => P.lev(i));

  let g = tmpl.replace(/\|\|\(R>>=(\d),m=X\/R\|0,X%=R,([^()]*)m([^()]*)\)/, (_, n, a, b) => '||' + a + '(X-(X%=R>>=' + n + '))/R' + b);
  const fStart = g.indexOf('(');
  const HEAD = g.slice(fStart + i0, g.indexOf('DATA'));
  const TAIL = g.slice(g.indexOf('DATA') + 4).slice(0, 24);
  const headDigits = [...HEAD].map(c => c.charCodeAt() + off - 1);
  const Bn = BigInt(B);
  let hv = 0n; for (const d of headDigits) hv = hv * Bn + BigInt(d);
  const codeLen = Buffer.byteLength(g) - 4;

  const traced = norm.replace(sb.RN, 'EV.push(0)').replace(sb.WR, '(m=WT[m],EV.push(-1-m),' + levExpr + ')').replace(sb.DEC, '(b=!!T[I++],EV.push([b,++t]))');
  const ths = ['9e6','8e6','7e6','6e6','5e6','4e6','3e6','2e6','1e7','1e6'];

  // Lock prefix for R=i=2: q0=1, q1=4 (for B=142, HEAD="*", digit 56: 2*142=284, 284>>3=35, q0=1 -> [35,70), next 35*142=4970, 4970>>3=621, (56-35)*142=2982 -> 2982/621=4.80 -> q1=4!)
  let baseLv = {...opt.levels};
  baseLv[D.keys[0]] = 1;
  baseLv[D.keys[1]] = 4;
  // Re-optimize k >= 2
  const wq = D.keys.map(k => Lvals[baseLv[k]]);
  let bc = sb.cost(D, P, wq);
  for (let pass = 0; pass < 4; pass++) {
    let imp = 0;
    for (let k = 2; k < D.keys.length; k++) {
      const oq = baseLv[D.keys[k]];
      for (const d of [-2,-1,1,2]) {
        const ni = oq + d; if (ni < 0 || ni >= Lvals.length) continue;
        wq[k] = Lvals[ni]; const cc = sb.cost(D, P, wq);
        if (cc < bc - 1e-9) { bc = cc; baseLv[D.keys[k]] = ni; imp = 1; break; }
        else wq[k] = Lvals[baseLv[D.keys[k]]];
      }
    }
    if (!imp) break;
  }
  console.log(`B=${B} R=i=${i0} ${levExpr} ${ordArrStr}: code=${codeLen}, opt_data=${(bc*7/Math.log2(B)).toFixed(2)}B, side=${(D.keys.length*3/Math.log2(B)).toFixed(2)}B`);

  // Collect single + pair low-cost perturbations
  const baseW = D.keys.map(k => Lvals[baseLv[k]]);
  const baseC = sb.cost(D, P, baseW);
  const singles = [];
  for (let k = 2; k < D.keys.length; k++) {
    for (const d of [-1, 1]) {
      const ni = baseLv[D.keys[k]] + d;
      if (ni < 0 || ni >= Lvals.length) continue;
      baseW[k] = Lvals[ni];
      const dc = (sb.cost(D, P, baseW) - baseC) * 7 / Math.log2(B);
      baseW[k] = Lvals[baseLv[D.keys[k]]];
      if (dc < 0.6) singles.push({k, ni, dc});
    }
  }
  singles.sort((a,b) => a.dc - b.dc);
  const perts = [{dc: 0, lv: baseLv, desc: 'base'}];
  for (const s of singles) perts.push({dc: s.dc, lv: {...baseLv, [D.keys[s.k]]: s.ni}, desc: `k${s.k}=${s.ni}`});
  for (let i = 0; i < Math.min(18, singles.length); i++) {
    for (let j = i + 1; j < Math.min(18, singles.length); j++) {
      if (singles[i].k === singles[j].k) continue;
      if (singles[i].dc + singles[j].dc > 0.6) continue;
      perts.push({
        dc: singles[i].dc + singles[j].dc,
        lv: {...baseLv, [D.keys[singles[i].k]]: singles[i].ni, [D.keys[singles[j].k]]: singles[j].ni},
        desc: `k${singles[i].k}+k${singles[j].k}`
      });
    }
  }
  perts.sort((a,b) => a.dc - b.dc);
  console.log(`  ${perts.length} perturbations ready`);

  let best = null, tried = 0;
  for (const pt of perts) {
    if (tried >= maxTries) break;
    const EV = [];
    new Function('T','EV','WT','console','var I=0;'+traced)(P.bits, EV, pt.lv, {log(){}});
    for (const th of ths) {
      tried++;
      const TH = +th;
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
      if (!best || n < best.n) {
        best = {n, th, payload: p, tl, Dcnt, Rfin: R, dc: pt.dc, desc: pt.desc};
        console.log(`    HIT #${tried}: total=${codeLen+n} (code=${codeLen} + payload=${n}, D=${Dcnt}, tl=${tl}, Rfin=${R}, th=${th}, ${pt.desc}, dc=+${pt.dc.toFixed(2)})`);
      }
    }
  }
  if (best) {
    const prog = g.replace(/R<\de\d/, 'R<' + best.th).replace('DATA', () => best.payload);
    const got = [];
    new Function('console', prog)({log: s => got.push(s)});
    if (got.length !== W.length || new Set(got).size !== W.length || !got.every(w => W.includes(w))) throw 'SELF-CHECK FAILED!';
    const tot = Buffer.byteLength(prog);
    console.log(`>>> VERIFIED TOTAL=${tot}!`);
    fs.writeFileSync(`best_${tot}_B${B}_i${i0}.js`, prog);
  }
}

runSearch(142, 2, 2, '.6-m/7', '[3,5,t=1,2]', 'oeiauyrlhntspgwcmdkfbvzxjq', 800);
