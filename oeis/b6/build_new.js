const fs = require('fs');
const { pack } = require('../gh/oeis/build/pack.js');

const [,, TF, PF, OF, BEAM = '32'] = process.argv;
const P = fs.readFileSync(PF, 'utf8');
let tmpl = fs.readFileSync(TF, 'utf8').replace(/\n$/, '');

const DEC = /R=\(b=X<\(y=R(\*p|\/(\+\+t))(\|0|\|1)\)\)\?y:\(X-=y,R-y\)/;
const RN = /for\(([^;]*);R<(\d+e\d+);R\*=(14[124])\)(h=(?:h\/14[124]\|0)?\|\|.*?,X=X\*14[124]\+--h%14[124](?:,h=h\/14[124]\|0)?);/;
const d = tmpl.match(DEC), r = tmpl.match(RN);
if (!d || !r) throw new Error('pattern not found');

const bits = [];
for (const ch of P) { const v = ch.charCodeAt(); if (v > 127) throw 'non-ascii'; for (let k = 6; k >= 0; k--) bits.push(v >> k & 1); }
const Q = [];
const pExpr = d[1] === '*p' ? 'p' : '(1/++t)';
const traced = tmpl
  .replace(DEC, `(b=!!T[I++],Q.push(${pExpr}),b)`)
  .replace(RN, (m, a) => a + ';')
  .replace(/eval\(s\)(\}?)$/, 'OUT(s)$1')
  .replace(/LEN/g, P.length - 1);
let got;
new Function('T', 'Q', 'OUT', 'var I=0;' + traced)(bits, Q, s => got = s);
if (got !== P || Q.length !== bits.length) throw new Error('trace mismatch');
let ideal = 0;
for (let j = 0; j < Q.length; j++) ideal -= Math.log2(bits[j] ? Q[j] : 1 - Q[j]);

const or1 = d[3] === '|1';
const TH0 = +r[2], B = +r[3], BB = BigInt(B);
const R0 = +((tmpl.match(/R=i=(\d+)/) || [, 1])[1]);
const val = B == 144 ? c => c >> 11 ? c % 57344 + 297361 : c + 17 : (B == 142 ? c => c + 15 : c => c + 14);
const digits = c => { const o = []; for (let h = val(c); h; h = h / B | 0) o.push(--h % B); return o; };
const TAILS = tmpl.slice(tmpl.indexOf('DATA') + 4).match(/^\*\/[^;]*/)[0] + '0';
const TAIL = [...TAILS].flatMap(c => digits(c.charCodeAt()));

function pk(pd) {
  const cs = [];
  if (B == 141 || B == 142) {
    const dmin1 = B - 128;
    const off = B - 127;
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
  return null;
}

function encode(T) {
  let R = R0, L = 0n, D = 0;
  for (let j = 0; j < Q.length; j++) {
    while (R < T) { R *= B; L *= BB; D++; }
    const y = or1 ? R * Q[j] | 1 : R * Q[j] | 0;
    if (y < 1 || y >= R) return null;
    if (bits[j]) R = y; else { L += BigInt(y); R -= y; }
  }
  for (let tl = Math.min(TAIL.length, D); tl >= 0; tl--) {
    let tv = 0n;
    for (const dg0 of TAIL.slice(0, tl)) tv = tv * BB + BigInt(dg0);
    const M = BB ** BigInt(tl), V = L + ((tv - L) % M + M) % M;
    if (V >= L + BigInt(R) || V >= BB ** BigInt(D)) continue;
    const dg = []; let v = V;
    for (let j = 0; j < D; j++) { dg.push(Number(v % BB)); v /= BB; }
    dg.reverse();
    const s = pk(dg.slice(0, D - tl));
    if (s == null || s.includes('*/') || s.endsWith('*')) continue;
    return s;
  }
  return null;
}

let payload, th;
for (th of [TH0, 8e6, 7e6, 6e6, 5e6, 4e6, 3e6, 2e6, 1e7]) {
  payload = encode(th);
  if (payload != null) break;
}
if (payload == null) throw new Error('no encoding');
let prog = tmpl.replace(/R<\d+e\d+;R\*=/, 'R<' + th.toExponential().replace('+', '') + ';R*=').replace(/LEN/g, P.length - 1).replace('DATA', () => payload);
const k = prog.indexOf('*/0;') + 4;
const code = prog.slice(k);
const pc = pack(code, +BEAM);
prog = prog.slice(0, k) + pc;
if (Buffer.from(prog).toString() !== prog) throw new Error('not valid UTF-8');
fs.writeFileSync(OF, prog);
const pb = Buffer.byteLength(payload);
console.error(`ideal=${(ideal / Math.log2(B)).toFixed(2)} payload=${pb} code=${code.length}->${pc.length} total=${Buffer.byteLength(prog)} th=${th}`);
