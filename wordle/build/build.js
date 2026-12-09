// usage: node build.js tmpl.js out.js
// Range-encodes the trace's (bit, p) sequence with the decoder's exact arithmetic in base 144, then packs the
// digits into chars. A char's digits come out least significant first, so the digit list is parsed from its end:
//   last digit d>=16: 1-byte char d-16;  d<=12, or d=13 after a digit <48: 2-byte char;  otherwise 3-byte char.
// The code right after the payload comment (`*/00` of `g+0`, or the rest of F's source when the comment sits in F's parameter list) doubles as the last digits.
// With the `y+O` 3-byte mapping (no `%57344` fold) 2048 of the 3-digit values have no char; the encoder then tries
// thresholds and initial ranges `R=1`/`R=2` until the digit stream avoids them (see README, "Coding").
const fs = require('fs'); const { trace } = require('./lib.js');

function build(src, opts = {}) {
  const { tmpl, bits, Q, div, OR, XR, T: T0, B, R0, O, FD, ideal } = trace(src);
  // FD (`y=-~(F+0)[C](i++)%65534`, radix 145): an invalid byte (0xFF) reads as U+FFFD, which maps to 0; any other char c to c+1
  const ych = FD ? c => (c + 1) % 65534 : c => c, chy = FD ? y => y ? y - 1 : 65533 : y => y;
  const val = O == null ? c => c >> 11 ? c % 57344 + 297361 : c + 17 : c => (c = ych(c)) >> 11 ? c + O : c + 17; // the decoder's char -> bijective base-144 number
  const digits = c => { const o = []; for (let h = val(c); h; h = h / B | 0) o.push(--h % B); return o; };
  // the payload comment lives either in g=_=>/*DATA*/0 (read as g+0) or in F=(/*DATA*/... (read as F+0)
  // F's parameters may precede the comment (`F=(S,/*DATA*/k=0,q)`): everything from `(` to `/*` is then a fixed head
  const FM = /F=\([^)]*?\/\*DATA/.test(tmpl);
  const PRE = FM ? tmpl.match(/F=(\([^)]*?\/\*)DATA/)[1] : '_=>/*';
  const AFTER = FM ? tmpl.slice(tmpl.indexOf('DATA*/') + 4, tmpl.lastIndexOf('};F(') + 1) : '*/00';
  const TAIL = [...AFTER.slice(0, 12)].flatMap(c => digits(c.charCodeAt()));
  // `i` may start inside PRE (e.g. `R=i=1` reads the `/*` of `(/*`): those chars are fixed leading digits of the code value
  // `F(X=h=i='')` starts reading at index 0 ('' indexes like 0 and `i++` makes it 1)
  const I0 = /F\(X=h=i=''\)/.test(tmpl) ? 0 : +(tmpl.match(/i=(\d+);F=/) || [0, PRE.length])[1];
  const HEAD = [...PRE.slice(I0)].flatMap(c => digits(c.charCodeAt())), HK = HEAD.length;
  let HV = 0n; for (const d of HEAD) HV = HV * BigInt(B) + BigInt(d);
  const BB = BigInt(B);
  const char3 = O == null ? v => { const t = v - 297361; return t < 2048 ? t + 57344 : t; }
    : v => { const y = v - O; if (y < 2048 || y > (FD ? 65533 : 65535)) return null; const t = chy(y); return t < 55296 || t >= 57344 ? t : null; };

  function encode(T, R00) {
    let R = R00, L = 0n, D = 0;
    for (let j = 0; j < Q.length; j++) {
      while (R < T) { R *= B; L *= BB; D++; }
      const y = XR ? (R / Q[j]) ^ OR : (div ? R / Q[j] : R * Q[j]) | OR;
      if (y < 1 || y >= R) return null;
      if (bits[j]) R = y; else { L += BigInt(y); R -= y; }
    }
    for (let tl = Math.min(TAIL.length, D); tl >= 0; tl--) {
      let tv = 0n; for (const d of TAIL.slice(0, tl)) tv = tv * BB + BigInt(d);
      const M = BB ** BigInt(tl), HB = HV * BB ** BigInt(D - HK), lo = L > HB ? L : HB, V = lo + ((tv - lo) % M + M) % M;
      if (V >= L + BigInt(R) || V >= BB ** BigInt(D) || V >= HB + BB ** BigInt(D - HK)) continue; // the decoder starts with X=0: no digit above the D read ones
      const dg = []; let v = V; for (let j = 0; j < D; j++) { dg.push(Number(v % BB)); v /= BB; } dg.reverse();
      const s = pack(dg.slice(HK, D - tl)); if (s == null || s.includes('*/')) continue;
      return s;
    }
    return null;
  }
  function pack(pd) {
    const cs = [];
    for (let k = pd.length - 1; k >= 0;) {
      const x = pd[k];
      if (x >= 16) { cs.push(chy(x - 16)); k--; }
      else if (k >= 1 && (x + 1) * B + pd[k - 1] + 1 - 17 <= 2047) { cs.push(chy((x + 1) * B + pd[k - 1] + 1 - 17)); k -= 2; }
      else if (k < 1 && x * B + B - 16 <= 2047) return null;
      else { if (k < 2) return null; const t = char3(((x + 1) * B + pd[k - 1] + 1) * B + pd[k - 2] + 1); if (t == null) return null; cs.push(t); k -= 3; }
    }
    return String.fromCharCode(...cs.reverse());
  }
  // `R=i=5` needs the code value in the bottom 1/5 of the range; when the first decisions rule that out, fall back to `R=1;i=5`.
  // `R=2` (any code value in the bottom half) is the same size as `R=1` and gives another digit stream.
  const R0s = opts.R0s || (HK ? [R0] : [...new Set([R0, 1, 2])]), Ts = opts.Ts || [T0, 8e6, 7e6, 6e6, 5e6, 4e6, 3e6, 1e7];
  let payload, th, r0;
  search: for (r0 of R0s) for (th of Ts) { payload = encode(th, r0); if (payload != null) break search; }
  if (payload == null) return null;
  let tm = tmpl;
  if (r0 != R0) tm = tm.replace(/R=(i=)?\d+;(i=\d+;)?/, 'R=' + r0 + ';i=' + PRE.length + ';');
  const prog = tm.replace(/R<(\d+e\d+|\d+)&&/, 'R<' + th.toExponential().replace('+', '') + '&&').replace('DATA', () => payload);
  if (Buffer.from(prog).toString() !== prog) throw 'not valid UTF-8';
  // self-check: read and decode the payload exactly like the template does
  {
    const S = PRE + payload + AFTER;
    let i = I0, R = r0, X = 0, h = 0;
    for (let j = 0; j < Q.length; j++) {
      while (R < th) { R *= B; h = h || val(S.charCodeAt(i++)); X = X * B + --h % B; h = h / B | 0; }
      const y = XR ? (R / Q[j]) ^ OR : (div ? R / Q[j] : R * Q[j]) | OR, b = X < y;
      if (b != bits[j]) throw 'selfcheck failed at ' + j;
      R = b ? y : (X -= y, R - y);
    }
  }
  const bl = t => Buffer.byteLength(t) - (FD ? 2 * t.split('\ufffd').length - 2 : 0); // U+FFFD is written as the single byte 0xFF
  const n = [0, 0, 0]; for (const c of payload) n[bl(c) - 1]++;
  return { prog, bytes: toBytes(prog, FD), r0, th, ideal: ideal / Math.log2(B), payload: bl(payload), n, code: Buffer.byteLength(tm) - 4, total: bl(prog) };
}
function toBytes(prog, FD) { // with FD every U+FFFD (only ever in the payload) becomes the invalid byte 0xFF
  const b = Buffer.from(prog); if (!FD) return b;
  const o = []; for (let i = 0; i < b.length; i++) if (b[i] == 0xef && b[i + 1] == 0xbf && b[i + 2] == 0xbd) { o.push(0xff); i += 2; } else o.push(b[i]);
  return Buffer.from(o);
}
module.exports = { build, toBytes };

if (require.main === module) {
  const r = build(fs.readFileSync(process.argv[2], 'utf8'));
  if (!r) throw 'no encoding';
  fs.writeFileSync(process.argv[3], r.bytes);
  console.error('ideal', r.ideal.toFixed(1), 'payload', r.payload, 'chars', r.n.join('/'), 'code', r.code, 'total', r.total, 'th', r.th, 'R', r.r0);
}
