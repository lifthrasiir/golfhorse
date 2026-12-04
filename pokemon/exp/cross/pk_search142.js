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

// Fast JS trace + encode for a given template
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

function tryEncodeAll(tmpl, EV, bestTotal) {
  const TAIL_STR = tmpl.slice(tmpl.indexOf('DATA') + 4).slice(0, 12);
  const TAIL = [...TAIL_STR].map(c => c.charCodeAt() + off - 1);
  const codeLen = Buffer.byteLength(tmpl) - 4;
  let best = null;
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
      for (let tl = Math.min(TAIL.length, 6); tl >= 0; tl--) {
        if (codeLen + Dcnt - tl >= bestTotal) continue;
        let tv = 0n;
        for (let k = 0; k < tl; k++) tv = tv * Bn + BigInt(TAIL[k]);
        const M = Bn ** BigInt(tl);
        const delta = ((tv - Llo) % M + M) % M;
        if (delta >= BigInt(R)) continue;
        const dg2 = dg.slice();
        let carry = Number(delta), idx = Dcnt - 1;
        while (carry > 0 && idx >= 0) {
          const s = dg2[idx] + carry;
          dg2[idx] = s % B;
          carry = (s / B) | 0;
          idx--;
        }
        if (carry > 0) continue;
        const s = pk142(dg2.slice(0, Dcnt - tl));
        if (!s || s.includes('*/') || s.endsWith('*')) continue;
        const pLen = Buffer.byteLength(s);
        const total = codeLen + pLen;
        if (total < bestTotal) {
          const tm2 = tmpl.replace(/R<\de\d/, 'R<' + th).replace(/\/(\+\+t)\|[01]/, '/$1|' + orBit);
          const prog = tm2.replace('DATA', () => s);
          if (Buffer.from(prog).toString() !== prog) continue;
          bestTotal = total;
          best = {prog, tmpl: tm2, total, payload: pLen, code: codeLen, th, tl, orBit};
        }
        break;
      }
    }
  }
  return best;
}

const orig = fs.readFileSync('entry.tmpl.js', 'utf8').trim().replace('B=141', 'B=142').replace('+14', '+15');
const alt = fs.readFileSync('exp/fw/alt_rshift_2661.tmpl.js', 'utf8').trim().replace('B=141', 'B=142').replace('+14', '+15');

const baseOrd = [...orig.match(/"(_[^"]{30,})"/)[1]];
let best = { total: 2661 };

let seed = 12345;
function rand() { seed = (seed * 1664525 + 1013904223) >>> 0; return seed / 4294967296; }

for (const [label, baseTmpl] of [['orig-142', orig], ['alt-142', alt]]) {
  console.log(`=== Searching ${label} ===`);
  for (let trial = 0; trial < 200; trial++) {
    const ord = baseOrd.slice();
    if (trial > 0) {
      const nswaps = 1 + (rand() * 3 | 0);
      for (let s = 0; s < nswaps; s++) {
        const a = 20 + (rand() * 15 | 0);
        const b = 20 + (rand() * 15 | 0);
        [ord[a], ord[b]] = [ord[b], ord[a]];
      }
    }
    const ordStr = ord.join('');
    const tmpl = baseTmpl.replace(baseOrd.join(''), ordStr);
    const { EV, ideal } = traceTmpl(tmpl);
    if (trial === 0) console.log(`  base ideal=${ideal.toFixed(3)} code=${Buffer.byteLength(tmpl)-4}`);
    if (ideal + Buffer.byteLength(tmpl) - 4 > best.total + 1.5) continue;
    const hit = tryEncodeAll(tmpl, EV, best.total);
    if (hit) {
      best = hit;
      console.log(`  NEW BEST [${label} trial=${trial}]: total=${hit.total} (payload=${hit.payload}, code=${hit.code}, th=${hit.th}, tl=${hit.tl}, orBit=${hit.orBit}, ideal=${ideal.toFixed(3)})`);
      fs.writeFileSync('/tmp/pk_best.js', hit.prog);
      fs.writeFileSync('/tmp/pk_best.tmpl.js', hit.tmpl);
    }
  }
}
