// Runs a decoder template in trace mode: true bits in, probabilities out.
// The template expands the payload into base-B digits (a 2-byte char h is the digit pair h+K, K=128B-128),
// renormalizes with `R<T&&(R*=B,X=X*B+U[i++]),` and decides with `R=(b=X<(y=R*p|0))?y:(X-=y,R-y)`.
const { bits: mk, W } = require('../exp/bits.js');
const DEC = /R=\(b=X<\(y=R\*p\|0\)\)\?y:\(X-=y,R-y\)/;
const RN = /R<(\d+e\d+|\d+)&&\(R\*=(\d+),X=(?:~~)?X\*\2\+U\[i\+\+\]\),/;
const EXP = /c\+=(\d+)\)\/(\d+)\|0,c%\2\]/;
function trace(tmpl) {
  tmpl = tmpl.replace(/\n$/, '');
  const Y = tmpl.match(/Y="([a-z]{26})"/)[1];
  const bits = mk(Y);
  const rn = tmpl.match(RN), ex = tmpl.match(EXP);
  if (!DEC.test(tmpl) || !rn || !ex) throw 'pattern not found';
  const T = +rn[1], B = +rn[2], K = +ex[1];
  if (+ex[2] != B || K != 128 * B - 128 || B * B - K > 2048 || T * B >= 2 ** 31) throw 'bad radix constants';
  const traced = tmpl.replace(DEC, '(b=!!__T[__I++],__Q.push(p))').replace(RN, '');
  const out = [], Q = [];
  new Function('__T', '__Q', 'console', 'var __I=0;' + traced)(bits, Q, { log: s => out.push(s) });
  if (out.length !== W.length || new Set(out).size !== W.length || !out.every(w => W.includes(w)) || Q.length !== bits.length)
    throw 'trace output mismatch ' + out.length + ' ' + Q.length + '/' + bits.length;
  let ideal = 0; Q.forEach((p, j) => ideal -= Math.log2(bits[j] ? p : 1 - p));
  const R0 = +(tmpl.match(/R=i=(\d+)/) || [0, 1])[1];
  return { tmpl, bits, Q, T, B, K, R0, ideal, code: Buffer.byteLength(tmpl) - 4 };
}
module.exports = { trace, W };
