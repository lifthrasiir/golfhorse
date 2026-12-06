// Exact linecost & trace for current entry.tmpl.js (arbitrary renorm var, base 141/142/144)
const fs = require('fs');
const [,, pf = 'src/prog.js', tf = 'entry.tmpl.js'] = process.argv;
const P = fs.readFileSync(pf, 'utf8');
const tmpl = fs.readFileSync(tf, 'utf8').replace(/\n$/, '');

const DEC = /([a-zA-Z])=\(b=X<\(y=\1(\*p|\/(\+\+t))(\|0|\|1)\)\)\?y:\(X-=y,\1-y\)/;
const RN = /for\(([^;]*);([a-zA-Z])<(\d+e\d+);\2\*=(14[124])\)(h=(?:h\/14[124]\|0)?\|\|.*?,X=X\*14[124]\+--h%14[124](?:,h=h\/14[124]\|0)?);/;
const d = tmpl.match(DEC), r = tmpl.match(RN);
if (!d || !r) throw new Error('pattern not found');

const bits = [];
for (const ch of P) { const v = ch.charCodeAt(); if (v > 127) throw 'non-ascii'; for (let k = 6; k >= 0; k--) bits.push(v >> k & 1); }
const Q = [];
const pExpr = d[2] === '*p' ? 'p' : '(1/++t)';
const traced = tmpl
  .replace(DEC, `(b=!!T[I++],Q.push(${pExpr}),b)`)
  .replace(RN, (m, a) => a + ';')
  .replace(/eval\(s\)(\}?)$/, 'OUT(s)$1')
  .replace(/LEN/g, P.length - 1);
let got;
new Function('T', 'Q', 'OUT', 'var I=0;' + traced)(bits, Q, s => got = s);
if (got !== P || Q.length !== bits.length) throw new Error('trace mismatch');

const B = +r[4];
const lB = Math.log2(B);
const cc = [];
let totalBits = 0;
for (let i = 0; i < P.length; i++) {
  let s = 0;
  for (let k = 0; k < 7; k++) {
    const j = i * 7 + k;
    s -= Math.log2(bits[j] ? Q[j] : 1 - Q[j]);
  }
  totalBits += s;
  cc.push(s / lB);
}

const lines = P.split('\n');
let pos = 0;
const rows = [];
for (let idx = 0; idx < lines.length; idx++) {
  const l = lines[idx];
  const len = l.length + (idx < lines.length - 1 ? 1 : 0);
  const c = cc.slice(pos, pos + len).reduce((a, b) => a + b, 0);
  rows.push({ line: idx + 1, cost: c, bpc: (c * lB) / len, len, text: l });
  pos += len;
}
console.log(`Total ideal (base ${B}): ${(totalBits / lB).toFixed(2)} bytes (bits=${totalBits.toFixed(1)}, raw=${P.length} chars)`);
console.log('\n--- TOP 45 MOST EXPENSIVE LINES ---');
const sorted = [...rows].sort((a, b) => b.cost - a.cost);
for (const row of sorted.slice(0, 45)) {
  console.log(`${String(row.line).padStart(3)} ${row.cost.toFixed(2).padStart(7)} B (${row.bpc.toFixed(2)} bpc, len=${String(row.len).padStart(3)})  ${row.text.slice(0, 100)}`);
}
