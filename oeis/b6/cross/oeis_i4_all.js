const fs = require('fs');
const P = fs.readFileSync('oeis/src/prog.js', 'utf8');
const tmpl = fs.readFileSync('oeis/entry.tmpl.js', 'utf8').trim();
const DEC = /e=\(b=X<\(y=e\/(\+\+t)(\|0|\|1)\)\)\?y:\(X-=y,e-y\)/;
const RN = /for\(([^;]*);e<(\d+e\d+);e\*=(14[124])\)(h=.*?,X=X\*14[124]\+--h%14[124]);/;

function firstCV(progPrefix) {
  const bits = [];
  for (const ch of progPrefix) { const v = ch.charCodeAt(); for (let k = 6; k >= 0; k--) bits.push(v >> k & 1); }
  const traced = tmpl
    .replace(DEC, '(b=!!T[I++],Q.push(1/++t),b)')
    .replace(RN, (m, a) => a + ';')
    .replace(/eval\(s\)$/, 'OUT(s)')
    .replace(/LEN/g, progPrefix.length - 1);
  const Q = [];
  new Function('T', 'Q', 'OUT', 'var I=0;' + traced)(bits, Q, () => {});
  let R = 1, L = 0n, D = 0, Bn = 142n;
  for (let j = 0; j < Q.length; j++) {
    while (R < 9e6) { R *= 142; L *= Bn; D++; }
    const y = (R * Q[j]) | 1;
    if (bits[j]) R = y; else { L += BigInt(y); R -= y; }
  }
  return Number(L * 1000000n / (Bn ** BigInt(D))) / 1e6;
}

const lines = P.split('\n');
for (const ch of 'pqrstuvwxyz') {
  const cv = firstCV(ch + '=a=>a.reduce((n,h)=>n+h,0n)');
  const hit = (cv >= 0.098592 && cv < 0.100352) ? ' <--- HIT e=i=4!' : '';
  console.log(`${ch}=a=>... : cv=${cv.toFixed(6)}${hit}`);
}
