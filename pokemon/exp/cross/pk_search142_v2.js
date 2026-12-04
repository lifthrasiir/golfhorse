const fs = require('fs');
const {W, SET, PRE} = require(process.cwd() + '/exp/cm.js');

const B = 142, off = 15, dmin1 = 14, Bn = 142n;
const THS = [];
for (const exp of [3,4,5,6]) for (let m = 1; m <= 9; m++) THS.push(`${m}e${exp}`);
THS.push('1e7');

function pk142(pd) {
  const cs = [];
  for (let k = pd.length - 1; k >= 0;) {
    const x = pd[k];
    if (x >= dmin1) { cs.push(x - dmin1); k--; }
    else {
      if (k < 1) return null;
      const c = 1 + pd[k - 1] + B * (1 + x) - off;
      if (c > 2047) return null;
      cs.push(c); k -= 2;
    }
  }
  return String.fromCharCode(...cs.reverse());
}

function traceTmpl(tmpl) {
  const RN_RE = /R<\de\d&&\(R\*=B=142,h=h\/B\|0\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+15,X=X\*B\+--h%B\)/;
  const DEC_RE = /R=\(b=X<\(y=R\/(\+\+t)\|([01])\)\)\?y:\(X-=y,R-y\)/;
  const ORC = "K<0?[...ORD].slice(l+1).some(c=>PRE.has(s+c)):K?PRE.has(s+[...ORD][K]):SET.has(s)";
  const ORD = tmpl.match(/"(_[^"]{30,})"/)[1];
  const t0 = tmpl.replace(RN_RE, '0').replace(DEC_RE, '(b=REC(' + ORC + '))');
  const bits = [];
  new Function('REC', 'SET', 'PRE', 'ORD', 'console', t0)(
    b => (bits.push(+!!b), !!b), SET, PRE, ORD, {log: () => {}}
  );
  const tTrace = tmpl.replace(RN_RE, 'EV.push(0)').replace(DEC_RE, '(b=!!T[I++],EV.push([b,$1]))');
  const EV = [];
  new Function('T', 'EV', 'console', 'var I=0;' + tTrace)(bits, EV, {log: () => {}});
  let ideal = 0;
  for (const e of EV) if (e && e.length) ideal -= Math.log2(e[0] ? 1 / e[1] : 1 - 1 / e[1]);
  return { EV, ideal: ideal / Math.log2(B) };
}

// Unused single-char identifiers in pokemon/entry.tmpl.js (used: R,i,F,s,L,l,D,K,t,j,k,c,B,h,X,b,y)
const FREE_IDS = [...'$ACDEGHIJMNOPQSTUVWYZadefgmnopqruvwxz_'].filter(ch => !'RiFsLlDKtjkcBhXby'.includes(ch));
// Plus s and L themselves can be swapped or replaced
const S_CANDS = ['s', ...FREE_IDS];
const L_CANDS = ['L', ...FREE_IDS];

// Rename s -> sNew, L -> lNew safely in template
function renameParams(tmpl, sNew, lNew) {
  // Replace parameter s and L only as identifiers (not inside strings or property names like slice, charCodeAt, console.log)
  // In pokemon/entry.tmpl.js:
  // s appears at: /*DATA*/s,  s.slice(  F(s+  console.log(s)
  // L appears at: ,L,  [-L,  ~L,  slice(L-j)  ,-~L)
  let t = tmpl;
  if (sNew !== 's') {
    t = t.replace('/*DATA*/s,', `/*DATA*/${sNew},`)
         .replace('s.slice(', `${sNew}.slice(`)
         .replace('F(s+"', `F(${sNew}+"`)
         .replace('console.log(s)', `console.log(${sNew})`);
  }
  if (lNew !== 'L') {
    t = t.replace(/(\/\*DATA\*\/[^,]+,)L,/, `$1${lNew},`)
         .replace('[-L,', `[-${lNew},`)
         .replace('~L,', `~${lNew},`)
         .replace('slice(L-j)', `slice(${lNew}-j)`)
         .replace(',-~L)', `,-~${lNew})`);
  }
  return t;
}

function tryEncodeWithFreeTail(tmpl, EV, bestTotal) {
  const codeLen = Buffer.byteLength(tmpl) - 4;
  let best = null;
  const dStar = '*'.charCodeAt() + off - 1;
  const dSlash = '/'.charCodeAt() + off - 1;
  const dComma = ','.charCodeAt() + off - 1;

  for (const orBit of [0, 1]) {
    for (const th of THS) {
      let R = 3;
      const dg = [];
      let ok = true;
      for (let i = 0; i < EV.length; i++) {
        const e = EV[i];
        if (e === 0) {
          if (R < +th) { R *= B; dg.push(0); if (R >= 2147483648) { ok = false; break; } }
        } else {
          const y = (R / e[1]) | orBit;
          if (y < 1 || y >= R) { ok = false; break; }
          if (e[0]) R = y;
          else {
            let carry = y, idx = dg.length - 1;
            while (carry > 0 && idx >= 0) {
              const s = dg[idx] + carry;
              dg[idx] = s % B;
              carry = (s / B) | 0;
              idx--;
            }
            if (carry > 0) { ok = false; break; }
            R -= y;
          }
        }
      }
      if (!ok) continue;
      const Dcnt = dg.length;
      const tailW = Math.min(8, Dcnt);
      let Llo = 0n;
      for (let k = Dcnt - tailW; k < Dcnt; k++) Llo = Llo * Bn + BigInt(dg[k]);

      // Try tl = 5 (*/s,L), 4 (*/s,), 3 (*/s), 2 (*/)
      const tryTail = (tailArr, sNew, lNew) => {
        const tl = tailArr.length;
        if (codeLen + Dcnt - tl >= bestTotal) return;
        let tv = 0n;
        for (let k = 0; k < tl; k++) tv = tv * Bn + BigInt(tailArr[k]);
        const M = Bn ** BigInt(tl);
        const delta = ((tv - Llo) % M + M) % M;
        if (delta >= BigInt(R)) return;
        const dg2 = dg.slice();
        let carry = Number(delta), idx = Dcnt - 1;
        while (carry > 0 && idx >= 0) {
          const s = dg2[idx] + carry;
          dg2[idx] = s % B;
          carry = (s / B) | 0;
          idx--;
        }
        if (carry > 0) return;
        const s = pk142(dg2.slice(0, Dcnt - tl));
        if (!s || s.includes('*/') || s.endsWith('*')) return;
        const pLen = Buffer.byteLength(s);
        const total = codeLen + pLen;
        if (total < bestTotal) {
          const tm2 = renameParams(tmpl, sNew, lNew)
            .replace(/R<\de\d/, 'R<' + th)
            .replace(/\/(\+\+t)\|[01]/, '/$1|' + orBit);
          const prog = tm2.replace('DATA', () => s);
          if (Buffer.from(prog).toString() !== prog) return;
          bestTotal = total;
          best = {prog, tmpl: tm2, total, payload: pLen, code: codeLen, th, tl, orBit, sNew, lNew};
        }
      };

      // Check tl=5 and tl=4 only if potentially better than bestTotal
      if (codeLen + Dcnt - 5 < bestTotal) {
        // Compute range of [Llo, Llo+R) mod 142^5 to quickly filter feasible (sNew, lNew)
        const M5 = Bn ** 5n;
        const lo5 = Llo % M5, hi5 = lo5 + BigInt(R) - 1n;
        for (const sNew of S_CANDS) {
          const dS = sNew.charCodeAt() + off - 1;
          for (const lNew of L_CANDS) {
            if (lNew === sNew) continue;
            const dL = lNew.charCodeAt() + off - 1;
            const tv5 = (((BigInt(dStar) * Bn + BigInt(dSlash)) * Bn + BigInt(dS)) * Bn + BigInt(dComma)) * Bn + BigInt(dL);
            const delta = ((tv5 - lo5) % M5 + M5) % M5;
            if (delta < BigInt(R)) tryTail([dStar, dSlash, dS, dComma, dL], sNew, lNew);
          }
        }
      }
      if (codeLen + Dcnt - 4 < bestTotal) {
        const M4 = Bn ** 4n;
        const lo4 = Llo % M4;
        for (const sNew of S_CANDS) {
          const dS = sNew.charCodeAt() + off - 1;
          const tv4 = ((BigInt(dStar) * Bn + BigInt(dSlash)) * Bn + BigInt(dS)) * Bn + BigInt(dComma);
          const delta = ((tv4 - lo4) % M4 + M4) % M4;
          if (delta < BigInt(R)) tryTail([dStar, dSlash, dS, dComma], sNew, 'L');
        }
      }
      if (codeLen + Dcnt - 3 < bestTotal) {
        const M3 = Bn ** 3n;
        const lo3 = Llo % M3;
        for (const sNew of S_CANDS) {
          const dS = sNew.charCodeAt() + off - 1;
          const tv3 = (BigInt(dStar) * Bn + BigInt(dSlash)) * Bn + BigInt(dS);
          const delta = ((tv3 - lo3) % M3 + M3) % M3;
          if (delta < BigInt(R)) tryTail([dStar, dSlash, dS], sNew, 'L');
        }
      }
      if (codeLen + Dcnt - 2 < bestTotal) {
        tryTail([dStar, dSlash], 's', 'L');
      }
    }
  }
  return best;
}

const orig = fs.readFileSync('entry.tmpl.js', 'utf8').trim().replace('B=141', 'B=142').replace('+14', '+15');
const baseOrd = [...orig.match(/"(_[^"]{30,})"/)[1]];
let best = { total: 2660 };

let seed = 777;
function rand() { seed = (seed * 1664525 + 1013904223) >>> 0; return seed / 4294967296; }

for (let trial = 0; trial < 150; trial++) {
  const ord = baseOrd.slice();
  if (trial > 0) {
    // Swap only among the last 10 rare chars (pos 25..34: q,j,é, ,.,-,♂,',2,♀) -> ~0 entropy cost!
    const nswaps = 1 + (rand() * 3 | 0);
    for (let s = 0; s < nswaps; s++) {
      const a = 25 + (rand() * 10 | 0);
      const b = 25 + (rand() * 10 | 0);
      [ord[a], ord[b]] = [ord[b], ord[a]];
    }
  }
  const tmpl = orig.replace(baseOrd.join(''), ord.join(''));
  const { EV, ideal } = traceTmpl(tmpl);
  if (ideal + 369 > best.total + 2.0) continue;
  const hit = tryEncodeWithFreeTail(tmpl, EV, best.total);
  if (hit) {
    best = hit;
    console.log(`NEW BEST [trial=${trial}]: total=${hit.total} (payload=${hit.payload}, code=${hit.code}, th=${hit.th}, tl=${hit.tl}, orBit=${hit.orBit}, s=${hit.sNew}, L=${hit.lNew}, ideal=${ideal.toFixed(3)})`);
    fs.writeFileSync('/tmp/pk_best2.js', hit.prog);
    fs.writeFileSync('/tmp/pk_best2.tmpl.js', hit.tmpl);
  }
}
