const fs = require('fs');
const { execFileSync } = require('child_process');
const P = fs.readFileSync('oeis/src/prog.js', 'utf8');
const lines = P.split('\n');
console.log('line 146 (0-idx):', lines[146]);
console.log('s in lines 0..145:', lines.slice(0, 146).filter(l => /\bs\b/.test(l)));

// Try moving line 146 ("s=[0n]") to line 0!
const lines2 = [lines[146], ...lines.slice(0, 146), ...lines.slice(147)];
const P2 = lines2.join('\n');
fs.writeFileSync('/tmp/oeis_prog_s0.js', P2);
execFileSync('node', ['oeis/verifier.js', 'oeis/oeis.txt', '/tmp/oeis_prog_s0.js'], { stdio: 'inherit' });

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
let ideal = 0;
for (let j = 0; j < Q.length; j++) ideal -= Math.log2(bits[j] ? Q[j] : 1 - Q[j]);
let R = 1, L = 0n, D = 0, Bn = 142n;
for (let j = 0; j < 200; j++) {
  while (R < 9e6) { R *= 142; L *= Bn; D++; }
  const y = (R * Q[j]) | 1;
  if (bits[j]) R = y; else { L += BigInt(y); R -= y; }
}
const cv = Number(L * 1000000n / (Bn ** BigInt(D))) / 1e6;
console.log(`Moved s=[0n] to line 0: ideal142=${(ideal/Math.log2(142)).toFixed(2)} B (vs 2763.68), cv=${cv.toFixed(6)} (target [0.098592, 0.100352))`);
