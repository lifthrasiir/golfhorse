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

function buildSmart(B, R0, i0, levExpr, ordArrStr, ordStr=null) {
  const off = B - 127;
  let tmpl = orig
    .replace('R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141',
             `R*=B=${B},h=h/B|0||(F+0).charCodeAt(i++)+${off},X=X*B+--h%B`)
    .replace('[K/0,j,v<s,!v[j]]', 'K/0+[j,v<s,!v[j]]')
    .replace('m/7-.5', levExpr)
    .replace('[t=1,2,3,5]', ordArrStr)
    .replace('R=i=3', `R=i=${i0}`);
  if (ordStr) tmpl = tmpl.replace('oeiauyrlhntspgwcmdkfbvzxjq', ordStr);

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
  console.log(`\n=== B=${B} R=i=${i0} HEAD="${HEAD}" lev=${levExpr} ord=${ordArrStr} codeLen=${codeLen} ===`);

  const traced = norm.replace(sb.RN, 'EV.push(0)').replace(sb.WR, '(m=WT[m],EV.push(-1-m),' + levExpr + ')').replace(sb.DEC, '(b=!!T[I++],EV.push([b,++t]))');
  const ths = ['9e6','8e6','7e6','6e6','5e6','4e6','3e6','2e6','1e7','1e6'];

  // Find valid prefix for HEAD if i0 < 3, else use opt.levels directly
  let baseLv = {...opt.levels};
  let locked = 0;
  if (i0 < 3) {
    const overlap = (Lval, R, Dcnt) => {
      if (Dcnt < headDigits.length) {
        const s = Bn ** BigInt(headDigits.length - Dcnt);
        return (Lval + BigInt(R)) * s > hv && Lval * s < hv + 1n;
      } else {
        const s = Bn ** BigInt(Dcnt - headDigits.length);
        return (Lval + BigInt(R)) > hv * s && Lval < (hv + 1n) * s;
      }
    };
    const maxQ = (i0 === 1 ? 5 : 2);
    locked = maxQ + 1;
    const TH = 8e6;
    const rn = (R, Lval, Dcnt) => (R < TH ? [R*B, Lval*Bn, Dcnt+1] : [R, Lval, Dcnt]);
    const hits = [];
    function dfsQ(idx, R, Lval, Dcnt, qs) {
      let st = [R, Lval, Dcnt];
      if (idx === 0) st = rn(...st);
      else if (idx === 4) {
        st = rn(...st);
        const sw = Lvals[qs[0]] + Lvals[qs[1]] + Lvals[qs[2]] + Lvals[qs[3]];
        const y = st[0] / (1 + Math.pow(3, 2 * sw)) | 0;
        if (y < 1 || y >= st[0]) return;
        st[1] += BigInt(y); st[0] -= y;
        if (!overlap(st[1], st[0], st[2])) return;
        st = rn(...st);
      } else { st = rn(...st); st = rn(...st); }
      const nR = st[0] >> 3; if (nR < 1) return;
      for (let q = 0; q < 8; q++) {
        const nL = st[1] + BigInt(q * nR);
        if (!overlap(nL, nR, st[2])) continue;
        qs.push(q);
        if (idx === maxQ) {
          const lv = {...opt.levels};
          for (let k = 0; k <= maxQ; k++) lv[D.keys[k]] = qs[k];
          const w = D.keys.map(k => Lvals[lv[k]]);
          hits.push({c: sb.cost(D, P, w), qs: [...qs], lv});
        } else dfsQ(idx + 1, nR, nL, st[2], qs);
        qs.pop();
      }
    }
    dfsQ(0, R0, 0n, 0, []);
    hits.sort((a,b) => a.c - b.c);
    if (!hits.length) { console.log('  no prefix hits'); return null; }
    baseLv = {...hits[0].lv};
    // Re-optimize unconstrained weights
    const wq = D.keys.map(k => Lvals[baseLv[k]]);
    let bc = sb.cost(D, P, wq);
    for (let pass = 0; pass < 4; pass++) {
      let imp = 0;
      for (let k = locked; k < D.keys.length; k++) {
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
    console.log(`  Best prefix qs=${hits[0].qs}, re-opt data=${(bc*7/Math.log2(B)).toFixed(2)}B`);
  } else {
    // For R=i=3, ensure key 0 is in lower third (q0 <= 2)
    if (baseLv[D.keys[0]] > 2) baseLv[D.keys[0]] = 2;
    locked = 1;
  }

  // Rank all single-weight ±1 perturbations by cost increase!
  const baseW = D.keys.map(k => Lvals[baseLv[k]]);
  const baseC = sb.cost(D, P, baseW);
  const perts = [{dc: 0, lv: baseLv}];
  for (let k = locked; k < D.keys.length; k++) {
    for (const d of [-1, 1]) {
      const ni = baseLv[D.keys[k]] + d;
      if (ni < 0 || ni >= Lvals.length) continue;
      baseW[k] = Lvals[ni];
      const dc = (sb.cost(D, P, baseW) - baseC) * 7 / Math.log2(B);
      baseW[k] = Lvals[baseLv[D.keys[k]]];
      if (dc < 1.0) {
        const lv = {...baseLv, [D.keys[k]]: ni};
        perts.push({dc, lv, desc: `k${k}${d>0?'+':'-'}`});
      }
    }
  }
  perts.sort((a,b) => a.dc - b.dc);
  console.log(`  Generated ${perts.length} low-cost perturbations (top 5 dc: ${perts.slice(0,5).map(p=>p.dc.toFixed(2)).join(', ')})`);

  let best = null;
  let tried = 0;
  for (const pt of perts) {
    if (best && pt.dc > 0.8) break;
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
        best = {n, th, payload: p, dc: pt.dc, desc: pt.desc || 'base'};
        console.log(`    HIT! total=${codeLen+n} (code=${codeLen} + payload=${n}, th=${th}, pert=${best.desc}, dc=+${pt.dc.toFixed(2)})`);
      }
    }
    if (best && tried > 200) break;
  }
  if (!best) { console.log(`  NO ENCODING after ${tried} tries`); return null; }
  const prog = g.replace(/R<\de\d/, 'R<' + best.th).replace('DATA', () => best.payload);
  const got = [];
  new Function('console', prog)({log: s => got.push(s)});
  if (got.length !== W.length || new Set(got).size !== W.length || !got.every(w => W.includes(w))) throw 'SELF-CHECK FAILED!';
  const tot = Buffer.byteLength(prog);
  console.log(`>>> VERIFIED TOTAL=${tot} (code=${tot-best.n} + payload=${best.n}, th=${best.th})`);
  fs.writeFileSync(`best_B${B}_i${i0}_${tot}.js`, prog);
  return {prog, tot};
}

buildSmart(142, 2, 2, '.6-m/7', '[3,t=1,5,2]');
buildSmart(142, 3, 3, 'm/7-.4', '[t=1,2,3,5]');
buildSmart(142, 1, 1, 'm/7-.4', '[5,t=1,3,2]');
