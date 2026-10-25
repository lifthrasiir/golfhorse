// usage: node build.js tmpl.js out.js
// Range-encodes the trace's (bit, p) sequence with the decoder's exact arithmetic in base B, then packs the
// digits: d<128 is a 1-byte char, d>=128 joins the next digit into the 2-byte char d*B+next-K.
// The tail `*/00` of `g+0` doubles as the last digits.
const fs = require('fs'); const { trace } = require('./lib.js');
const { tmpl, bits, Q, T: T0, B, K, R0, ideal, code } = trace(fs.readFileSync(process.argv[2], 'utf8'));
const TAIL = [...'*/00'].map(c => c.charCodeAt());
const BB = BigInt(B);

function encode(T) {
  let R = R0, L = 0n, D = 0;
  for (let j = 0; j < Q.length; j++) {
    while (R < T) { R *= B; L *= BB; D++; }
    const y = R * Q[j] | 0;
    if (y < 1 || y >= R) return null;
    if (bits[j]) R = y; else { L += BigInt(y); R -= y; }
  }
  for (let tl = Math.min(TAIL.length, D); tl >= 0; tl--) {
    let tv = 0n; for (const d of TAIL.slice(0, tl)) tv = tv * BB + BigInt(d);
    const M = BB ** BigInt(tl), V = L + ((tv - L) % M + M) % M;
    if (V >= L + BigInt(R) || V >= BB ** BigInt(D)) continue; // the decoder starts with X=0: no digit above the D read ones
    const dg = []; let v = V; for (let j = 0; j < D; j++) { dg.push(Number(v % BB)); v /= BB; } dg.reverse();
    const pd = dg.slice(0, D - tl);
    const s = pack(pd); if (s == null || s.includes('*/')) continue;
    return s;
  }
  return null;
}
// true when the digit list splits into whole chars (a pair-leading digit never ends it)
function pairEnd(pd) { let k = 0; while (k < pd.length) k += pd[k] >= 128 ? 2 : 1; return k === pd.length; }
function pack(pd) {
  if (!pairEnd(pd)) return null;
  let s = ''; for (let k = 0; k < pd.length; k++) s += String.fromCharCode(pd[k] >= 128 ? pd[k] * B + pd[++k] - K : pd[k]);
  return s;
}
let payload, th;
for (th of [T0, 8e6, 7e6, 6e6, 5e6, 4e6, 3e6]) { payload = encode(th); if (payload != null) break; }
if (payload == null) throw 'no encoding';
const prog = tmpl.replace(/R<(\d+e\d+|\d+)&&/, 'R<' + th.toExponential().replace('+', '') + '&&').replace('DATA', () => payload);
fs.writeFileSync(process.argv[3], prog);
// self-check: expand and decode the payload exactly like the template does
{
  const U = [...'_=>/*' + payload + '*/00'].flatMap(c => (c = c.charCodeAt()) > 127 ? [(c += K) / B | 0, c % B] : c);
  let i = 5, R = R0, X = 0;
  for (let j = 0; j < Q.length; j++) {
    while (R < th) { R *= B; X = X * B + U[i++]; }
    const y = R * Q[j] | 0, b = X < y;
    if (b != bits[j]) throw 'selfcheck failed at ' + j;
    R = b ? y : (X -= y, R - y);
  }
}
console.error('ideal', (ideal / Math.log2(B)).toFixed(1), 'ideal7', (ideal / 7).toFixed(1), 'payload', Buffer.byteLength(payload),
  'chars', payload.length, 'code', code, 'total', Buffer.byteLength(prog), 'th', th);
