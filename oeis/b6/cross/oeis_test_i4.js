const fs = require('fs');
const { execFileSync } = require('child_process');
const P = fs.readFileSync('oeis/src/prog.js', 'utf8');
// Swap z <-> s everywhere OUTSIDE the template literal (`...`)
const bt1 = P.indexOf('`');
const bt2 = P.indexOf('`', bt1 + 1);
const swap = s => s.replace(/\b([zs])\b/g, (_, c) => c === 'z' ? 's' : 'z');
const P2 = swap(P.slice(0, bt1)) + P.slice(bt1, bt2 + 1) + swap(P.slice(bt2 + 1));
fs.writeFileSync('/tmp/oeis_prog_zs.js', P2);

execFileSync('node', ['oeis/verifier.js', 'oeis/oeis.txt', '/tmp/oeis_prog_zs.js'], { stdio: 'inherit' });

const tmpl = fs.readFileSync('oeis/entry.tmpl.js', 'utf8').trim().replace('e=i=5', 'e=i=4');
const DEC = /e=\(b=X<\(y=e\/(\+\+t)(\|0|\|1)\)\)\?y:\(X-=y,e-y\)/;
const RN = /for\(([^;]*);e<(\d+e\d+);e\*=(14[124])\)(h=.*?,X=X\*14[124]\+--h%14[124]);/;
const bits = [];
for (const ch of P2) { const v = ch.charCodeAt(); for (let k = 6; k >= 0; k--) bits.push(v >> k & 1); }
const traced = tmpl
  .replace(DEC, '(b=!!T[I++],Q.push(1/++t),b)')
  .replace(RN, (m, a) => a + ';')
  .replace(/eval\(s\)$/, 'OUT(s)')
  .replace(/LEN/g, P2.length - 1);
const Q = [];
let got;
new Function('T', 'Q', 'OUT', 'var I=0;' + traced)(bits, Q, s => got = s);
if (got !== P2) throw new Error('trace mismatch');
let ideal = 0;
for (let j = 0; j < Q.length; j++) ideal -= Math.log2(bits[j] ? Q[j] : 1 - Q[j]);
console.log(`P2 (z<->s) ideal142 = ${(ideal/Math.log2(142)).toFixed(2)} B (vs baseline 2763.68 B)`);

// Try encoding with e=i=4 (HEAD='*', digit 56 in base 142) across thresholds!
const B = 142, off = 15, dmin1 = 14, Bn = 142n;
const HEAD = [42 + off - 1]; // '*' -> 56
const TAIL = [...'*/00'].map(c => c.charCodeAt() + off - 1);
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
const THS = [];
for (const exp of [4,5,6]) for (let m = 1; m <= 9; m++) THS.push(`${m}e${exp}`);
THS.push('1e7');

let best = null;
for (const th of THS) {
  let R = 4, Dcnt = 0, ok = true;
  const dg = [];
  const thN = +th;
  for (let j = 0; j < Q.length; j++) {
    while (R < thN) { R *= B; dg.push(0); Dcnt++; if (R >= 2147483648) { ok = false; break; } }
    if (!ok) break;
    const y = (R * Q[j]) | 1;
    if (y < 1 || y >= R) { ok = false; break; }
    if (bits[j]) R = y;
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
  if (!ok || dg[0] !== HEAD[0]) continue;
  const tailW = Math.min(8, Dcnt);
  let Llo = 0n;
  for (let k = Dcnt - tailW; k < Dcnt; k++) Llo = Llo * Bn + BigInt(dg[k]);
  for (let tl = TAIL.length; tl >= 0; tl--) {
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
    if (carry > 0 || dg2[0] !== HEAD[0]) continue;
    const s = pk142(dg2.slice(1, Dcnt - tl));
    if (!s || s.includes('*/') || s.endsWith('*')) continue;
    const pLen = Buffer.byteLength(s);
    console.log(`  HIT! th=${th} tl=${tl} payload=${pLen} B (vs current 2764 B!)`);
    if (!best || pLen < best.pLen) best = { s, pLen, th, tl };
    break;
  }
}
if (best) {
  const { pack } = require(process.cwd() + '/oeis/build/pack.js');
  const code = tmpl.slice(tmpl.indexOf('*/0;') + 4).replace('e<9e6', 'e<' + best.th).replace(/LEN/g, P2.length - 1);
  const pc = pack(code, 32);
  const prog = 'g=_=>/*' + best.s + '*/0;' + pc;
  fs.writeFileSync('/tmp/oeis_i4.js', prog);
  console.log(`Built oeis e=i=4: payload=${best.pLen} packed=${pc.length} total=${Buffer.byteLength(prog)} B (vs 3316 B)`);
} else {
  console.log('No hole-free hit across 28 thresholds for this single prog');
}
