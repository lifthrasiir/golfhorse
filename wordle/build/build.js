// usage: node build.js tmpl.js out.js
// Range-encodes the trace's (bit, p) sequence with the decoder's exact arithmetic in base 144, then packs the
// digits into chars. A char's digits come out least significant first, so the digit list is parsed from its end:
//   last digit d>=16: 1-byte char d-16;  d<=12, or d=13 after a digit <48: 2-byte char;  otherwise 3-byte char.
// The code right after the payload comment (`*/00` of `g+0`, or the rest of F's source when the comment sits in F's parameter list) doubles as the last digits.
const fs = require('fs'); const { trace } = require('./lib.js');
const { tmpl, bits, Q, div, T: T0, B, R0, ideal, code } = trace(fs.readFileSync(process.argv[2], 'utf8'));
const val = c => c >> 11 ? c % 57344 + 297361 : c + 17;   // the decoder's char -> bijective base-144 number
const digits = c => { const o = []; for (let h = val(c); h; h = h / 144 | 0) o.push(--h % 144); return o; };
// the payload comment lives either in g=_=>/*DATA*/0 (read as g+0) or in F=(/*DATA*/... (read as F+0)
const FM = /F=\(\/\*DATA/.test(tmpl);
const PRE = FM ? '(/*' : '_=>/*';
const AFTER = FM ? tmpl.slice(tmpl.indexOf('DATA*/') + 4, tmpl.lastIndexOf('};F(') + 1) : '*/00';
const TAIL = [...AFTER.slice(0, 12)].flatMap(c => digits(c.charCodeAt()));
const BB = BigInt(B);

function encode(T, R00) {
  let R = R00, L = 0n, D = 0;
  for (let j = 0; j < Q.length; j++) {
    while (R < T) { R *= B; L *= BB; D++; }
    const y = (div ? R / Q[j] : R * Q[j]) | 0;
    if (y < 1 || y >= R) return null;
    if (bits[j]) R = y; else { L += BigInt(y); R -= y; }
  }
  for (let tl = Math.min(TAIL.length, D); tl >= 0; tl--) {
    let tv = 0n; for (const d of TAIL.slice(0, tl)) tv = tv * BB + BigInt(d);
    const M = BB ** BigInt(tl), V = L + ((tv - L) % M + M) % M;
    if (V >= L + BigInt(R) || V >= BB ** BigInt(D)) continue; // the decoder starts with X=0: no digit above the D read ones
    const dg = []; let v = V; for (let j = 0; j < D; j++) { dg.push(Number(v % BB)); v /= BB; } dg.reverse();
    const s = pack(dg.slice(0, D - tl)); if (s == null || s.includes('*/')) continue;
    return s;
  }
  return null;
}
function pack(pd) {
  const cs = [];
  for (let k = pd.length - 1; k >= 0;) {
    const x = pd[k];
    if (x >= 16) { cs.push(x - 16); k--; }
    else if (x <= 12 || x == 13 && pd[k - 1] < 48) { if (k < 1) return null; cs.push(144 * x + pd[k - 1] + 128); k -= 2; }
    else { if (k < 2) return null; const t = ((x + 1) * 144 + pd[k - 1] + 1) * 144 + pd[k - 2] + 1 - 297361; cs.push(t < 2048 ? t + 57344 : t); k -= 3; }
  }
  return String.fromCharCode(...cs.reverse());
}
// `R=i=5` needs the code value in the bottom 1/5 of the range; when the first decisions rule that out, fall back to `R=1;i=5`.
let payload, th, r0, tm = tmpl;
search: for (r0 of [R0, 1]) for (th of [T0, 8e6, 7e6, 6e6, 5e6, 4e6, 3e6]) { payload = encode(th, r0); if (payload != null) break search; }
if (payload == null) throw 'no encoding';
if (r0 != R0) { tm = tm.replace('R=i='+PRE.length, 'R=1;i='+PRE.length); console.error('using R=1'); }
const prog = tm.replace(/R<(\d+e\d+|\d+)&&/, 'R<' + th.toExponential().replace('+', '') + '&&').replace('DATA', () => payload);
if (Buffer.from(prog).toString() !== prog) throw 'not valid UTF-8';
fs.writeFileSync(process.argv[3], prog);
// self-check: read and decode the payload exactly like the template does
{
  const S = PRE + payload + AFTER;
  let i = PRE.length, R = r0, X = 0, h = 0;
  for (let j = 0; j < Q.length; j++) {
    while (R < th) { R *= B; h = h || val(S.charCodeAt(i++)); X = X * B + --h % B; h = h / B | 0; }
    const y = (div ? R / Q[j] : R * Q[j]) | 0, b = X < y;
    if (b != bits[j]) throw 'selfcheck failed at ' + j;
    R = b ? y : (X -= y, R - y);
  }
}
const n = [0, 0, 0]; for (const c of payload) n[Buffer.byteLength(c) - 1]++;
console.error('ideal', (ideal / Math.log2(B)).toFixed(1), 'payload', Buffer.byteLength(payload), 'chars', n.join('/'),
  'code', Buffer.byteLength(tm) - 4, 'total', Buffer.byteLength(prog), 'th', th);
