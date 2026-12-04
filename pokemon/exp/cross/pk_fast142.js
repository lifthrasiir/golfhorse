const fs = require('fs');
const {W, SET, PRE} = require(process.cwd() + '/exp/cm.js');

const B = 142, off = 15, dmin1 = 14;
const THS = [];
for (const exp of [3,4,5,6]) for (let m = 1; m <= 9; m++) THS.push(`${m}e${exp}`);
THS.push('1e7');

function pk142(pd, len) {
  const cs = [];
  for (let k = len - 1; k >= 0;) {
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

const FREE_IDS = [...'$ACDEGHIJMNOPQSTUVWYZadefgmnopqruvwxz_'].filter(ch => !'RiFsLlDKtjkcBhXby'.includes(ch));
const S_CANDS = ['s', ...FREE_IDS];
const L_CANDS = ['L', ...FREE_IDS];

function renameParams(tmpl, sNew, lNew) {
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

const dStar = '*'.charCodeAt() + off - 1;
const dSlash = '/'.charCodeAt() + off - 1;
const dComma = ','.charCodeAt() + off - 1;
const M2 = B * B, M3 = M2 * B, M4 = M3 * B, M5 = M4 * B;

function tryEncodeFast(tmpl, EV, bestTotal) {
  const codeLen = Buffer.byteLength(tmpl) - 4;
  let best = null;
  const dg = new Uint8Array(2500);

  for (const orBit of [0, 1]) {
    for (const th of THS) {
      let R = 3, Dcnt = 0, ok = true;
      const thN = +th;
      for (let i = 0; i < EV.length; i++) {
        const e = EV[i];
        if (e === 0) {
          if (R < thN) { R *= B; dg[Dcnt++] = 0; if (R >= 2147483648) { ok = false; break; } }
        } else {
          const y = (R / e[1]) | orBit;
          if (y < 1 || y >= R) { ok = false; break; }
          if (e[0]) R = y;
          else {
            let carry = y, idx = Dcnt - 1;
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

      // Compute Llo mod M5 using exact float64 (M5 = 5.77e10 < 2^53)
      let Llo5 = 0;
      for (let k = Dcnt - 5; k < Dcnt; k++) Llo5 = Llo5 * B + dg[k];
      const Llo4 = Llo5 % M4, Llo3 = Llo5 % M3, Llo2 = Llo5 % M2;

      const finish = (tl, delta, sNew, lNew) => {
        if (codeLen + Dcnt - tl >= bestTotal) return false;
        const dg2 = dg.subarray(0, Dcnt).slice();
        let carry = delta, idx = Dcnt - 1;
        while (carry > 0 && idx >= 0) {
          const s = dg2[idx] + carry;
          dg2[idx] = s % B;
          carry = (s / B) | 0;
          idx--;
        }
        if (carry > 0) return false;
        const s = pk142(dg2, Dcnt - tl);
        if (!s || s.includes('*/') || s.endsWith('*')) return false;
        const pLen = Buffer.byteLength(s);
        const total = codeLen + pLen;
        if (total < bestTotal) {
          const tm2 = renameParams(tmpl, sNew, lNew)
            .replace(/R<\de\d/, 'R<' + th)
            .replace(/\/(\+\+t)\|[01]/, '/$1|' + orBit);
          const prog = tm2.replace('DATA', () => s);
          if (Buffer.from(prog).toString() !== prog) return false;
          bestTotal = total;
          best = {prog, tmpl: tm2, total, payload: pLen, code: codeLen, th, tl, orBit, sNew, lNew};
          return true;
        }
        return false;
      };

      if (codeLen + Dcnt - 5 < bestTotal) {
        const base5 = (dStar * B + dSlash) * M3;
        for (const sNew of S_CANDS) {
          const dS = sNew.charCodeAt() + off - 1;
          const bS = base5 + (dS * B + dComma) * B;
          for (const lNew of L_CANDS) {
            if (lNew === sNew) continue;
            const tv5 = bS + (lNew.charCodeAt() + off - 1);
            const delta = ((tv5 - Llo5) % M5 + M5) % M5;
            if (delta < R) finish(5, delta, sNew, lNew);
          }
        }
      }
      if (codeLen + Dcnt - 4 < bestTotal) {
        const base4 = (dStar * B + dSlash) * M2;
        for (const sNew of S_CANDS) {
          const tv4 = base4 + (sNew.charCodeAt() + off - 1) * B + dComma;
          const delta = ((tv4 - Llo4) % M4 + M4) % M4;
          if (delta < R) finish(4, delta, sNew, 'L');
        }
      }
      if (codeLen + Dcnt - 3 < bestTotal) {
        const base3 = (dStar * B + dSlash) * B;
        for (const sNew of S_CANDS) {
          const tv3 = base3 + (sNew.charCodeAt() + off - 1);
          const delta = ((tv3 - Llo3) % M3 + M3) % M3;
          if (delta < R) finish(3, delta, sNew, 'L');
        }
      }
      if (codeLen + Dcnt - 2 < bestTotal) {
        const tv2 = dStar * B + dSlash;
        const delta = ((tv2 - Llo2) % M2 + M2) % M2;
        if (delta < R) finish(2, delta, 's', 'L');
      }
    }
  }
  return best;
}

const orig = fs.readFileSync('entry.tmpl.js', 'utf8').trim().replace('B=141', 'B=142').replace('+14', '+15');
const baseOrd = [...orig.match(/"(_[^"]{30,})"/)[1]];
let best = { total: 2659 };

let seed = 20261204;
function rand() { seed = (seed * 1664525 + 1013904223) >>> 0; return seed / 4294967296; }

const tStart = Date.now();
for (let trial = 0; trial < 200; trial++) {
  const ord = baseOrd.slice();
  if (trial > 0) {
    const nswaps = 1 + (rand() * 3 | 0);
    for (let s = 0; s < nswaps; s++) {
      const a = 26 + (rand() * 9 | 0);
      const b = 26 + (rand() * 9 | 0);
      [ord[a], ord[b]] = [ord[b], ord[a]];
    }
  }
  const tmpl = orig.replace(baseOrd.join(''), ord.join(''));
  const { EV, ideal } = traceTmpl(tmpl);
  if (ideal + 369 > best.total + 1.5) continue;
  const hit = tryEncodeFast(tmpl, EV, best.total);
  if (hit) {
    best = hit;
    console.log(`NEW BEST [trial=${trial}, ${((Date.now()-tStart)/1000).toFixed(1)}s]: total=${hit.total} (payload=${hit.payload}, code=${hit.code}, th=${hit.th}, tl=${hit.tl}, orBit=${hit.orBit}, s=${hit.sNew}, L=${hit.lNew}, ideal=${ideal.toFixed(3)})`);
    fs.writeFileSync('/tmp/pk_best2.js', hit.prog);
    fs.writeFileSync('/tmp/pk_best2.tmpl.js', hit.tmpl);
  }
  if (Date.now() - tStart > 45000) { console.log(`Done ${trial} trials in 45s`); break; }
}
