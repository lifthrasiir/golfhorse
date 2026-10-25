// usage: node build.js tmpl.js out.js
// Range encoder matching the decoder's `for(;R<TH;R*=128)X=X*128+(S.charCodeAt(i++)&127)` / `R=(b=X<(y=R*p|0))?y:(X-=y,R-y)`.
const fs = require('fs'); const { trace } = require('./lib.js');
const { tmpl, bits, Q, ideal7 } = trace(fs.readFileSync(process.argv[2], 'utf8'));
const TH = +tmpl.match(/;\w<(\de\d);\w\*=128/)[1];
const OR1 = /\w=\w\*\w\|1\)/.test(tmpl);
// the source after the payload ("*/0" + the "0" appended by g+0) supplies the last digits
const TAIL = tmpl.slice(tmpl.indexOf('DATA') + 4).match(/^\*\/[^;]*/)[0] + '0';

// low end of the interval as base-128 digits, most significant first
const L = []; let R = 1;
const add = y => { for (let j = L.length - 1; y; j--) { y += L[j]; L[j] = y % 128; y = Math.floor(y / 128); } };
for (let j = 0; j < Q.length; j++) {
  for (; R < TH; R *= 128) L.push(0);
  const y = OR1 ? R * Q[j] | 1 : R * Q[j] | 0;
  if (y < 1 || y >= R) throw 'degenerate split at ' + j;
  if (bits[j]) R = y; else { add(y); R -= y; }
}
// pick V in [L, L+R) whose last tl digits equal the tail chars, maximizing tl
const D = L.length; let V, tl;
const lowN = n => { let v = 0; for (let j = D - n; j < D; j++) v = v * 128 + L[j]; return v; };
for (tl = Math.min(TAIL.length, 4); tl >= 0; tl--) {
  let tv = 0; for (const c of TAIL.slice(0, tl)) tv = tv * 128 + c.charCodeAt();
  const M = 128 ** tl, lo = lowN(tl), d = ((tv - lo) % M + M) % M;
  if (d < R) { V = L.slice(); const k = V.length - 1; let y = d; for (let j = k; y; j--) { y += V[j]; V[j] = y % 128; y = Math.floor(y / 128); } break; }
}
const dg = V.slice(0, D - tl);
// escape: '/' after '*' becomes U+00AF (decoder masks with &127)
let payload = '', esc = 0;
for (let j = 0; j < dg.length; j++) { const c = dg[j] == 47 && j && dg[j - 1] == 42 ? (esc++, 175) : dg[j]; payload += String.fromCharCode(c); }
const prog = tmpl.replace('DATA', () => payload);
fs.writeFileSync(process.argv[3], prog);
// self-check: decode with the recorded probabilities
{
  const S = '_=>/*' + payload + TAIL; let i = 5, R = 1, X = 0;
  for (let j = 0; j < Q.length; j++) {
    for (; R < TH; R *= 128) X = X * 128 + (S.charCodeAt(i++) & 127);
    const y = OR1 ? R * Q[j] | 1 : R * Q[j] | 0, b = X < y; R = b ? y : (X -= y, R - y);
    if (+b !== bits[j]) throw 'selfcheck failed at ' + j;
  }
}
console.error('ideal7', ideal7.toFixed(1), 'payload', payload.length, 'esc', esc, 'code', prog.length - payload.length, 'total', Buffer.byteLength(prog));
