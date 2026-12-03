const fs = require('fs');
const sb = require('/working_dir/c_7154b2c5e39c6fad/artifacts/file_generation/ttl=63d/intermediate/golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/build/sb.js');
const {W} = sb;

const orig = fs.readFileSync('/working_dir/c_7154b2c5e39c6fad/artifacts/file_generation/ttl=63d/intermediate/golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/entry.tmpl.js', 'utf8').trim();
const P0 = sb.parse(orig);
const D0 = sb.dump(P0);

// Fit continuous weights once!
const nk = D0.keys.length, rows = D0.rows, bits = P0.bits;
const wCont = new Float64Array(nk).fill(0.2), m = new Float64Array(nk), v = new Float64Array(nk);
for (let it = 1; it <= 500; it++) {
  const g = new Float64Array(nk);
  for (let n = 0; n < rows.length; n++) {
    const r = rows[n]; let dot = 0;
    for (let i = 0; i < r.length; i += 2) dot += wCont[r[i]] * r[i+1];
    const d = 1 / (1 + Math.exp(-dot)) - bits[n];
    for (let i = 0; i < r.length; i += 2) g[r[i]] += d * r[i+1];
  }
  for (let k = 0; k < nk; k++) {
    m[k] = 0.9*m[k] + 0.1*g[k]; v[k] = 0.999*v[k] + 0.001*g[k]*g[k];
    wCont[k] -= 0.015 * (m[k]/(1-0.9**it)) / (Math.sqrt(v[k]/(1-0.999**it)) + 1e-8);
  }
}

console.log('Continuous optimal weights for first 8 keys (E short & L short):');
const keyMap = {};
D0.keys.forEach((k, i) => { keyMap[k] = wCont[i]; if (i < 8) console.log(`  ${k.padEnd(22)} w=${wCont[i].toFixed(3)}`); });

// Notice! On E0 (root), the 4 weights decoded in order of perm [j0, j1, j2, j3] are:
//   NaN,j0,false,true ; NaN,j1,false,true ; NaN,j2,false,true ; NaN,j3,false,true
// Then E0=0, then L0 decodes:
//   Infinity,j0,false,true ; Infinity,j1,false,true ; Infinity,j2,false,true ; Infinity,j3,false,true
// Let's generate all 24 permutations of [1,2,3,5] and check exact integer match for B=142, R0=1, i0=1 (HEAD="/*") and R0=2, i0=2 (HEAD="*") and R0=1, i0=0 (HEAD="(/*")!

function perms(arr) {
  if (arr.length <= 1) return [arr];
  const res = [];
  for (let i = 0; i < arr.length; i++) {
    const rest = arr.filter((_, j) => j !== i);
    for (const p of perms(rest)) res.push([arr[i], ...p]);
  }
  return res;
}

const allPerms = perms([1, 2, 3, 5]);
const formulas = [
  ['m/7-.4', m => m/7 - 0.4],
  ['.6-m/7', m => 0.6 - m/7],
  ['m/7-.5', m => m/7 - 0.5],
  ['.5-m/7', m => 0.5 - m/7],
];

// Fast check of (B, R0, i0, formula, perm) using exact integer prefix + continuous cost penalty!
for (const [B, R0, i0, HEAD] of [
  [142, 1, 1, '/*'],
  [142, 2, 2, '*'],
  [142, 1, 0, '(/*'],
  [141, 1, 1, '/*'],
  [141, 2, 2, '*'],
  [141, 1, 0, '(/*'],
]) {
  const off = B - 127;
  const Bn = BigInt(B);
  const headDigits = [...HEAD].map(c => c.charCodeAt() + off - 1);
  let hv = 0n; for (const d of headDigits) hv = hv * Bn + BigInt(d);
  const overlap = (Lval, R, Dcnt) => {
    if (Dcnt < headDigits.length) {
      const s = Bn ** BigInt(headDigits.length - Dcnt);
      return (Lval + BigInt(R)) * s > hv && Lval * s < hv + 1n;
    } else {
      const s = Bn ** BigInt(Dcnt - headDigits.length);
      return (Lval + BigInt(R)) > hv * s && Lval < (hv + 1n) * s;
    }
  };

  let bestHit = null;
  for (const [fname, ffn] of formulas) {
    const Lvals = [...Array(8)].map((_, i) => ffn(i));
    // Pre-quantize all 45 weights
    const baseQ = {};
    for (const k of D0.keys) {
      let bi = 0;
      for (let i = 1; i < 8; i++) if (Math.abs(Lvals[i] - keyMap[k]) < Math.abs(Lvals[bi] - keyMap[k])) bi = i;
      baseQ[k] = bi;
    }
    const baseW = D0.keys.map(k => Lvals[baseQ[k]]);
    const baseCost = sb.cost(D0, P0, baseW) * 7 / Math.log2(B);

    for (const perm of allPerms) {
      const pKeys = [
        ...perm.map(j => `NaN,${j},false,true`),
        ...perm.map(j => `Infinity,${j},false,true`),
      ];
      const maxQ = (i0 === 0) ? 6 : (i0 === 1 ? 5 : 2);
      const TH = 8e6;
      const rn = (R, Lval, Dcnt) => (R < TH ? [R*B, Lval*Bn, Dcnt+1] : [R, Lval, Dcnt]);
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
            // Compute exact delta cost!
            const w = [...baseW];
            for (let k = 0; k <= maxQ; k++) w[D0.keys.indexOf(pKeys[k])] = Lvals[qs[k]];
            const c = sb.cost(D0, P0, w) * 7 / Math.log2(B);
            const pen = c - baseCost;
            if (!bestHit || c < bestHit.c) bestHit = {c, pen, baseCost, fname, perm, qs: [...qs]};
          } else dfsQ(idx + 1, nR, nL, st[2], qs);
          qs.pop();
        }
      }
      dfsQ(0, R0, 0n, 0, []);
    }
  }
  if (bestHit) {
    console.log(`B=${B} R0=${R0} i0=${i0} HEAD="${HEAD}" (-${headDigits.length}B): best=${bestHit.fname} perm=[${bestHit.perm}] qs=[${bestHit.qs}] pen=+${bestHit.pen.toFixed(2)}B (net ${(bestHit.pen - headDigits.length).toFixed(2)}B, data=${bestHit.c.toFixed(2)})`);
  }
}
