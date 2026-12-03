#!/usr/bin/env node
// Reproducible encoder/builder for fixed-weight base-141 templates:
//   node exp/fw/build_fw.js entry.tmpl.js entry.js
const fs = require('fs');
const {W, SET, PRE} = require('../cm.js');

const RN_RE = /R<\de\d&&\(R\*=B=141,h=h\/B\|0\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+14,X=X\*B\+--h%B\)/;
const DEC_RE = /R=\(b=X<\(y=R\/(\+\+t)\|([01])\)\)\?y:\(X-=y,R-y\)/;
const ORC = "K<0?[...ORD].slice(l+1).some(c=>PRE.has(s+c)):K?PRE.has(s+[...ORD][K]):SET.has(s)";

const THS = [
  '1e7','9e6','8e6','7e6','6e6','5e6','4e6','3e6','2e6','1e6',
  '9e5','8e5','7e5','6e5','5e5','4e5','3e5','2e5','1e5',
  '9e4','8e4','7e4','6e4','5e4','4e4','3e4','2e4','1e4',
  '9e3','8e3','7e3','6e3','5e3','4e3','3e3','2e3','1e3'
];

function getBits(src) {
  const ORD = src.match(/"([^"]{30,})"\[/)[1];
  const t = src.replace(RN_RE, '0').replace(DEC_RE, '(b=REC(' + ORC + '))');
  const bits = [], out = [];
  new Function('REC', 'SET', 'PRE', 'ORD', 'console', t)(
    b => (bits.push(+!!b), !!b), SET, PRE, ORD, {log: s => out.push(s)}
  );
  if (out.length !== W.length || new Set(out).size !== W.length || !out.every(w => SET.has(w))) {
    throw new Error('oracle output mismatch ' + out.length);
  }
  return bits;
}

function pack141(dg) {
  const cs = [];
  for (let j = dg.length - 1; j >= 0;) {
    const d = dg[j--];
    if (d >= 13) cs.push(d - 13);
    else {
      if (j < 0) return null;
      cs.push(141 * d + dg[j--] + 128);
    }
  }
  return String.fromCharCode(...cs.reverse());
}

function build(tmpl) {
  tmpl = tmpl.replace(/\n$/, '');
  const decMatch = tmpl.match(DEC_RE);
  if (!RN_RE.test(tmpl) || !decMatch) throw new Error('template pattern not found');
  const orBit = +decMatch[2];
  const R0 = /^R=i=3;/.test(tmpl) ? 3 : 1;
  const bits = getBits(tmpl);

  const tTrace = tmpl
    .replace(RN_RE, 'EV.push(0)')
    .replace(DEC_RE, '(b=!!T[I++],EV.push([b,$1]))');
  const EV = [], out = [];
  new Function('T', 'EV', 'console', 'var I=0;' + tTrace)(bits, EV, {log: s => out.push(s)});
  if (out.length !== W.length || new Set(out).size !== W.length) {
    throw new Error('trace output mismatch ' + out.length);
  }

  let ideal = 0;
  for (const e of EV) if (e && e.length) ideal -= Math.log2(e[0] ? 1 / e[1] : 1 - 1 / e[1]);

  const TAIL = tmpl.slice(tmpl.indexOf('DATA') + 4).slice(0, 24);
  if (/[^\x00-\x7f]/.test(TAIL)) throw new Error('non-ascii tail');
  const Bn = 141n;
  let best = null;

  for (const th of THS) {
    let R = R0, L = 0n, Dcnt = 0, ok = true;
    for (const e of EV) {
      if (e === 0) {
        if (R < +th) { R *= 141; L *= Bn; Dcnt++; if (R >= 2 ** 31) { ok = false; break; } }
      } else {
        const y = (R / e[1]) | orBit;
        if (y < 1 || y >= R) { ok = false; break; }
        if (e[0]) R = y; else { L += BigInt(y); R -= y; }
      }
    }
    if (!ok) continue;
    let V, tl;
    for (tl = Math.min(TAIL.length, Dcnt); tl >= 0; tl--) {
      let tv = 0n;
      for (const c of TAIL.slice(0, tl)) tv = tv * Bn + BigInt(c.charCodeAt() + 13);
      const M = Bn ** BigInt(tl);
      V = L + (((tv - L) % M) + M) % M;
      if (V < L + BigInt(R)) break;
    }
    if (V >= Bn ** BigInt(Dcnt)) continue;
    const dg = [];
    for (let j = 0; j < Dcnt; j++) { dg.push(Number(V % Bn)); V /= Bn; }
    dg.reverse();
    dg.length = Dcnt - tl;
    const payload = pack141(dg);
    if (!payload || payload.includes('*/') || payload.endsWith('*')) continue;
    const prog = tmpl.replace(/R<\de\d/, 'R<' + th).replace('DATA', () => payload);
    const total = Buffer.byteLength(prog);
    const pLen = Buffer.byteLength(payload);
    if (!best || total < best.total) {
      best = {prog, total, payload: pLen, code: total - pLen, th, tl, ideal: ideal / Math.log2(141.56)};
    }
  }
  if (!best) throw new Error('no valid encoding found');

  // Self-check
  const got = [];
  new Function('console', best.prog)({log: s => got.push(s)});
  if (got.length !== W.length || new Set(got).size !== W.length || !got.every(w => SET.has(w))) {
    throw new Error('SELF-CHECK FAILED ' + got.length);
  }
  return best;
}

module.exports = {build, getBits, pack141};
if (require.main === module) {
  const src = fs.readFileSync(process.argv[2], 'utf8');
  const r = build(src);
  if (process.argv[3]) fs.writeFileSync(process.argv[3], r.prog);
  console.log(`REAL ${r.total} B (payload ${r.payload}, code ${r.code}, th ${r.th}, tl ${r.tl}, ideal ${r.ideal.toFixed(2)})`);
}
