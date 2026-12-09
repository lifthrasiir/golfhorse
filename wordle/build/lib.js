// Runs a decoder template in trace mode: true bits in, probabilities out.
// The template reads the payload lazily as base-144 digits (see README, "Coding"): it renormalizes with
// `R<T&&(R*=144,h=h||(...charCodeAt(i++)...),X=X*144+--h%144,h=h/144|0),` and decides with
// `R=(b=X<(y=R*p|0))?y:(X-=y,R-y)`.
const { bits: mk, W } = require('../exp/bits.js');
// The decision is either `y=R*p|0` (p = P(1)) or `y=R/++t|0` (P(1) = 1/t after the increment); Q holds p or the divisor.
const DEC = /R=\(b=X<\(y=R\*p\|0\)\)\?y:\(X-=y,R-y\)/, DECD = /R=\(b=X<\(y=R\/\+\+t([|^])(\d)\)\)\?y:\(X-=y,R-y\)/;
const RN = /R<(\d+e\d+|\d+)&&\(R\*=1\d\d,h=h\|\|(?:\(\(y=\([gF]\+0\)(?:\.charCodeAt|\[C\])\(i\+\+\)\)>>11\?(y%57344\+297361|y\+(\d+e\d+|\d+)):y\+17\)|\(y=(-~)?\(F\+0\)\[C\]\(i\+\+\)(?:%65534)?\)\+\(y>>11\?(\d+e\d+|\d+):17\)),X=X\*1\d\d\+--h%1\d\d,h=h\/1\d\d\|0\),/;
function trace(tmpl) {
  tmpl = tmpl.replace(/\n$/, '');
  const orig = tmpl; // `R*=B=144,…X=X*B+--h%B,h=h/B|0` (the radix in a variable) traces like the literal form
  // the deferred renorm `h=h/B|0||(…),X=X*B+--h%B` keeps h-1 and divides on the next read: the same digit stream
  tmpl = tmpl.replace(/h=h\/B\|0\|\|(\(y=(?:-~)?\(F\+0\)\[C\]\(i\+\+\)(?:%65534)?\)\+\(y>>11\?(?:\d+e\d+|\d+):17\)),X=X\*B\+--h%B\)/, 'h=h||$1,X=X*B+--h%B,h=h/B|0)');
  const RB = +((tmpl.match(/R\*=B=(\d+),/) || [0, 144])[1]); // the radix (144, or 145 with the 0xFF -> U+FFFD char)
  tmpl = tmpl.replace('R*=B=' + RB + ',', 'R*=' + RB + ',').replace('X=X*B+--h%B,h=h/B|0', 'X=X*' + RB + '+--h%' + RB + ',h=h/' + RB + '|0');
  const Y = tmpl.match(/Y="([a-z]{26})"/)[1];
  const bits = mk(Y);
  const rn = tmpl.match(RN);
  const div = DECD.test(tmpl), OR = div ? +tmpl.match(DECD)[2] : 0, XR = div && tmpl.match(DECD)[1] == '^'; // `|K` (K=0..9) rounds y the same way in the decoder
  if (!(div || DEC.test(tmpl)) || !rn) throw 'pattern not found';
  const T = +rn[1], B = RB, FD = !!rn[4]; // FD: `-~y%65534` maps U+FFFD (an invalid byte) to 0 and every other char c to c+1
  if (T * B >= 2 ** 31) throw 'bad radix constants';
  const traced = div ? tmpl.replace(DECD, '(b=!!__T[__I++],__Q.push(++t))') : tmpl.replace(DEC, '(b=!!__T[__I++],__Q.push(p))').replace(RN, '');
  const out = [], Q = [];
  new Function('__T', '__Q', 'console', 'var __I=0,B=' + B + ';' + traced)(bits, Q, { log: s => out.push(s) });
  if (out.length !== W.length || new Set(out).size !== W.length || !out.every(w => W.includes(w)) || Q.length !== bits.length)
    throw 'trace output mismatch ' + out.length + ' ' + Q.length + '/' + bits.length;
  let ideal = 0; Q.forEach((p, j) => { if (div) p = 1 / p; ideal -= Math.log2(bits[j] ? p : 1 - p); });
  const R0 = +(tmpl.match(/R=(?:i=)?(\d+)/) || [0, 1])[1];
  // 3-byte chars: `y%57344+297361` folds U+E000-U+E7FF into the surrogate gap (complete code);
  // `y+O` uses U+0800-U+D7FF only, so 2048 of the 3-digit values are a hole the encoder must avoid
  const O = rn[3] ? +rn[3] : rn[5] ? +rn[5] : null;
  return { tmpl: orig, bits, Q, div, OR, XR, T, B, R0, O, FD, ideal, code: Buffer.byteLength(orig) - 4 };
}
module.exports = { trace, W };
