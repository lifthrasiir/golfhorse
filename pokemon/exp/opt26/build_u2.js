#!/usr/bin/env node
// Fast exact base-142 builder + tail-matcher (free s, L, u param names) for pokemon templates
// Usage: node build_u2.js <tmpl.js> [out.js]
const fs = require('fs');
const {W, SET, PRE} = require('/Users/senokay/Works/git/golfhorse/pokemon/exp/cm.js');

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
  const bits = [], out0 = [];
  new Function('REC', 'SET', 'PRE', 'ORD', 'console', t0)(
    b => (bits.push(+!!b), !!b), SET, PRE, ORD, {log: s => out0.push(s)}
  );
  if (out0.length !== W.length || new Set(out0).size !== W.length) {
    throw new Error('oracle mismatch: ' + out0.length);
  }
  const tTrace = tmpl.replace(RN_RE, 'EV.push(0)').replace(DEC_RE, '(b=!!T[I++],EV.push([b,$1]))');
  const EV = [], out1 = [];
  new Function('T', 'EV', 'console', 'var I=0;' + tTrace)(bits, EV, {log: s => out1.push(s)});
  if (out1.length !== W.length || new Set(out1).size !== W.length) {
    throw new Error('trace mismatch: ' + out1.length);
  }
  let ideal = 0;
  for (const e of EV) if (e && e.length) ideal -= Math.log2(e[0] ? 1 / e[1] : 1 - 1 / e[1]);
  return { EV, ideal: ideal / Math.log2(B) };
}

// Safely rename s and L (only identifier tokens outside string literals)
function renameSL(tmpl, sNew, lNew) {
  if (sNew === 's' && lNew === 'L') return tmpl;
  // Split around string literals so we never touch inside "..."
  const parts = tmpl.split(/("[^"]*")/);
  for (let i = 0; i < parts.length; i += 2) {
    let p = parts[i];
    if (sNew !== 's') {
      // Avoid touching .slice, console, etc. — use \bs\b
      p = p.replace(/\bs\b/g, '\x01');
    }
    if (lNew !== 'L') {
      p = p.replace(/\bL\b/g, '\x02');
    }
    if (sNew !== 's') p = p.replace(/\x01/g, sNew);
    if (lNew !== 'L') p = p.replace(/\x02/g, lNew);
    parts[i] = p;
  }
  return parts.join('');
}

const dStar = '*'.charCodeAt() + off - 1;
const dSlash = '/'.charCodeAt() + off - 1;
const dComma = ','.charCodeAt() + off - 1;
const M2 = B * B, M3 = M2 * B, M4 = M3 * B, M5 = M4 * B;

function build142(tmpl, R0 = 3) {
  tmpl = tmpl.trim();
  const { EV, ideal } = traceTmpl(tmpl);
  const codeLen = Buffer.byteLength(tmpl) - 4;

  // Detect used single-letter identifiers outside strings so free params never collide
  const noStr = tmpl.replace(/"[^"]*"/g, '');
  const used = new Set(noStr.match(/\b[A-Za-z_$]\b/g) || []);
  const ALL_IDS = [...'$ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_'];
  const FREE = ALL_IDS.filter(ch => !used.has(ch));
  const S_CANDS = ['s', ...FREE];
  const L_CANDS = ['L', ...FREE];

  // Check if template actually starts with /*DATA*/s,L,
  const hasSL = /\/\*DATA\*\/s,L,/.test(tmpl);
  const TAIL_STR = tmpl.slice(tmpl.indexOf('DATA') + 4).slice(0, 10);
  const TAIL_DG = [...TAIL_STR].map(c => c.charCodeAt() + off - 1);

  let best = null;
  const dg = new Uint8Array(2600);

  for (const orBit of [0, 1]) {
    for (const th of THS) {
      let R = R0, Dcnt = 0, ok = true;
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

      let Llo5 = 0;
      for (let k = Dcnt - 5; k < Dcnt; k++) Llo5 = Llo5 * B + dg[k];
      const Llo4 = Llo5 % M4, Llo3 = Llo5 % M3, Llo2 = Llo5 % M2;

      const finish = (tl, delta, sNew, lNew) => {
        if (best && codeLen + Dcnt - tl >= best.total) return false;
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
        if (!best || total < best.total) {
          const tm2 = renameSL(tmpl, sNew, lNew)
            .replace(/R<\de\d/, 'R<' + th)
            .replace(/\/(\+\+t)\|[01]/, '/$1|' + orBit);
          const prog = tm2.replace('DATA', () => s);
          if (Buffer.from(prog).toString('utf8') !== prog) return false;
          best = {prog, tmpl: tm2, total, payload: pLen, code: codeLen, th, tl, orBit, sNew, lNew, ideal};
          return true;
        }
        return false;
      };

      if (hasSL) {
        // Try tl=5 (*/s,L)
        if (!best || codeLen + Dcnt - 5 < best.total) {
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
        // Try tl=4 (*/s,)
        if (!best || codeLen + Dcnt - 4 < best.total) {
          const base4 = (dStar * B + dSlash) * M2;
          for (const sNew of S_CANDS) {
            const tv4 = base4 + (sNew.charCodeAt() + off - 1) * B + dComma;
            const delta = ((tv4 - Llo4) % M4 + M4) % M4;
            if (delta < R) finish(4, delta, sNew, 'L');
          }
        }
        // Try tl=3 (*/s)
        if (!best || codeLen + Dcnt - 3 < best.total) {
          const base3 = (dStar * B + dSlash) * B;
          for (const sNew of S_CANDS) {
            const tv3 = base3 + (sNew.charCodeAt() + off - 1);
            const delta = ((tv3 - Llo3) % M3 + M3) % M3;
            if (delta < R) finish(3, delta, sNew, 'L');
          }
        }
      }
      // Try tl=2..0 fixed tail
      for (let tl = Math.min(2, TAIL_DG.length); tl >= 0; tl--) {
        if (best && codeLen + Dcnt - tl >= best.total) break;
        let tv = 0, M = 1;
        for (let k = 0; k < tl; k++) { tv = tv * B + TAIL_DG[k]; M *= B; }
        const Llo = Llo5 % M;
        const delta = ((tv - Llo) % M + M) % M;
        if (delta < R && finish(tl, delta, 's', 'L')) break;
      }
    }
  }
  if (!best) return null;
  // Self-check!
  const got = [];
  new Function('console', best.prog)({log: s => got.push(s)});
  if (got.length !== W.length || new Set(got).size !== W.length || !got.every(w => SET.has(w))) {
    throw new Error('SELF-CHECK FAILED! got=' + got.length);
  }
  return best;
}

module.exports = { build142, traceTmpl };

if (require.main === module) {
  const tmpl = fs.readFileSync(process.argv[2], 'utf8').trim();
  const r = build142(tmpl);
  if (!r) { console.error('No valid base-142 encoding found'); process.exit(1); }
  console.log(`VERIFIED ${r.total} B (code ${r.code} + payload ${r.payload}, ideal142=${r.ideal.toFixed(3)}, th=${r.th}, tl=${r.tl}, orBit=${r.orBit}, s=${r.sNew}, L=${r.lNew})`);
  if (process.argv[3]) fs.writeFileSync(process.argv[3], r.prog);
  if (process.argv[4]) fs.writeFileSync(process.argv[4], r.tmpl);
}
