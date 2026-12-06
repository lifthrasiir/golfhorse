// Test Part A (src/prog.js) improvements for correctness + exact ideal cost under new w=[...x,...z] model!
const fs = require('fs');
const E_LINES = fs.readFileSync('oeis.txt', 'utf8').trim().split('\n');
const E_SET = new Set(E_LINES);
const origP = fs.readFileSync('src/prog.js', 'utf8');
const baseTmpl = fs.readFileSync('entry.tmpl.js', 'utf8').replace(/\n$/, '');

const newTmpl = baseTmpl
  .replace('a=A.slice(-4),a[3]+D', 'A.slice(-4),a=A.slice(-1),a+D,D')
  .replace('x=z.map((c,j)=>j+c+o)', 'x=z.map((c,j)=>[j,c,o])')
  .replace('[-o,d,[,A.slice(-2),o]].map((c,j)=>g[c]=g[c]||', '[...x,...z].map((c,j)=>g[[j,c]]=g[[j,c]]||')
  .replace('/9,', '/60,').replace('.08', '.01');

function checkProg(src) {
  for (const [re, what] of [[/\?\?/,'??'],[/\?\.(?!\d)/,'?.'],[/\.at\(/,'.at()'],[/(\|\||&&)=/,'logical assign']])
    if (re.test(src)) return 'COMPAT:' + what;
  const out = [];
  const orig = console.log;
  console.log = (...a) => a.forEach(x => (x + '').split('\n').forEach(w => out.push(w)));
  try { new Function('', src)(); } catch (e) { console.log = orig; return 'THROW:' + e.message; }
  console.log = orig;
  const seen = new Set();
  for (const w of out) {
    if (!E_SET.has(w) || seen.has(w)) return 'BAD:' + w.slice(0, 40);
    seen.add(w);
  }
  if (seen.size !== E_LINES.length) return `MISS:${seen.size}/${E_LINES.length}`;
  return 'OK';
}

function idealCost(src, tmpl) {
  const DEC = /([a-zA-Z])=\(b=X<\(y=\1(\*p|\/(\+\+t))(\|0|\|1)\)\)\?y:\(X-=y,\1-y\)/;
  const RN = /for\(([^;]*);([a-zA-Z])<(\d+e\d+);\2\*=(14[124])\)(h=(?:h\/14[124]\|0)?\|\|.*?,X=X\*14[124]\+--h%14[124](?:,h=h\/14[124]\|0)?);/;
  const d = tmpl.match(DEC), r = tmpl.match(RN);
  const bits = [];
  for (const ch of src) { const v = ch.charCodeAt(); for (let k = 6; k >= 0; k--) bits.push(v >> k & 1); }
  const Q = [];
  const pExpr = d[2] === '*p' ? 'p' : '(1/++t)';
  const traced = tmpl
    .replace(DEC, `(b=!!T[I++],Q.push(${pExpr}),b)`)
    .replace(RN, (m, a) => a + ';')
    .replace(/eval\(s\)(\}?)$/, 'OUT(s)$1')
    .replace(/LEN/g, src.length - 1);
  let got;
  new Function('T', 'Q', 'OUT', 'var I=0;' + traced)(bits, Q, s => got = s);
  if (got !== src) throw new Error('trace mismatch');
  let ideal = 0;
  for (let j = 0; j < Q.length; j++) ideal -= Math.log2(bits[j] ? Q[j] : 1 - Q[j]);
  return ideal / Math.log2(+r[4]);
}

// Compute A055512/(n*(n-1)) g3 residuals
const ids = require('../exp/ids.json');
const latL = E_LINES[ids.findIndex(x => x.a === 'A055512')].split(',').map(BigInt);
const latDiv = latL.map((v, n) => n < 2 ? v : v / BigInt(n * (n - 1)));
const latRes = latDiv.map((v, n) => v - (n > 3 ? latDiv[n-1]**4n * latDiv[n-3]**4n / latDiv[n-2]**6n / latDiv[n-4] : 0n));
const latLineOrig = origP.split('\n')[221]; // line 222
const latLineNew = latRes.join(',');

// Compute A000001 remaining 36 terms (excluding gcd(n,phi(n))==1 and bigOmega(n)==2)
const a1 = E_LINES[ids.findIndex(x => x.a === 'A000001')].split(',').map(Number);
const gcd = (a, b) => b ? gcd(b, a % b) : a;
const phi = n => { let c = 0; for (let k = 1; k <= n; k++) if (gcd(n, k) === 1) c++; return c; };
const bigO = n => { let c = 0, d = 2, x = n; while (d * d <= x) { while (x % d === 0) { c++; x /= d; } d++; } if (x > 1) c++; return c; };
const a1rem = [];
for (let n = 1; n < a1.length; n++) if (gcd(n, phi(n)) > 1 && bigO(n) !== 2) a1rem.push(a1[n]);
const a1rem1 = [];
for (let n = 1; n < a1.length; n++) if (gcd(n, phi(n)) > 1) a1rem1.push(a1[n]);

const baseC = idealCost(origP, newTmpl);
console.log(`Baseline src/prog.js (len=${origP.length}) under newTmpl: ${baseC.toFixed(2)} B`);

const edits = [
  ['1. Palindrome (n+"")[0]==n%10', s => s.replace("C(B+=0,n=>[...n+'']+''==[...n+''].reverse())", "C(B+=0,n=>(n+'')[0]==n%10)")],
  ['2. A005588 10->9', s => s.replace("r(n,10)-1n", "r(n,9)-1n").replace("s(k,10)-s(k,n-k)", "s(k,9)-s(k,n-k)")],
  ['3. Farey a=r.map(x=>x[0])', s => s.replace("M(95,r.map(x=>x[0]))\nM(97,r.slice(1).map(x=>x[0]))", "M(95,a=r.map(x=>x[0]))\nM(97,a.slice(1))")],
  ['4. A001034 n**3-n', s => s.replace("n*(n*n-1)/(n%2+1)", "(n**3-n)/(n%2+1)")],
  ['5. A001034 /8 on 11 nums', s => s.replace(",2520,5616,6048,7920,20160,25920,29120,62400,95040,126000,175560]", ",...[315,702,756,990,2520,3240,3640,7800,11880,15750,21945].map(n=>8*n)]")],
  ['6. A055512 /(n*(n-1)) in g3 (first line)', s => {
    const lines = s.split('\n');
    // Move A055512 (line 222, idx 221) to first line of s= (line 217, idx 216)
    const l217 = lines[216].slice(3); // remove s=`
    const other = [latLineNew, l217, lines[217], lines[218], lines[219], lines[220], lines[222], lines[223]];
    lines[216] = 's=`' + other[0];
    for (let k = 1; k < 8; k++) lines[216 + k] = other[k];
    lines[224] = '`.map((k,h)=>M(99,t=k.split`,`.map((x,n)=>(i[n]=j(x)+(n>3?i[n-1]**4n*i[n-3]**4n/i[n-2]**6n/i[n-4]:0n))*j(h||n<2?1:n*n-n),i=[])))';
    return lines.join('\n');
  }],
  ['7. A000001 K(n,p(n))<2 + r(n)==2', s => {
    const lines = s.split('\n');
    lines[213] = 'console.log(`' + lines[214];
    lines.splice(214, 1); // remove old line 215 (merged into 214)
    lines.splice(145, 0, `m(94,n=>n&&K(n,p(n))<2?1:r(n)==2?2:n&&a.shift(),a=[${a1rem.join(',')}])`);
    return lines.join('\n');
  }],
  ['8. A000001 K(n,p(n))<2 only', s => {
    const lines = s.split('\n');
    lines[213] = 'console.log(`' + lines[214];
    lines.splice(214, 1);
    lines.splice(145, 0, `m(94,n=>n&&K(n,p(n))<2?1:n&&a.shift(),a=[${a1rem1.join(',')}])`);
    return lines.join('\n');
  }],
  ['9. Move I=[...] (lines 210-211) to very end', s => {
    const lines = s.split('\n');
    const two = lines.splice(209, 2);
    lines.push(...two);
    return lines.join('\n');
  }],
  ['10. Mersenne half-diffs 2*k||1', s => {
    const lines = s.split('\n');
    const arr = JSON.parse(lines[209].match(/\[.*\]/)[0]);
    const half = arr.map(v => v >> 1);
    lines[209] = `M(99,I=[${half.join(',')}].map(k=>t+=2*k||1,t=0))`;
    return lines.join('\n');
  }],
  ['11. A000001 K(n,p(n))<2+r==2 AFTER line 145 (in delta block? no standalone)', s => {
    const lines = s.split('\n');
    lines[213] = 'console.log(`' + lines[214];
    lines.splice(214, 1);
    lines.push(`m(94,n=>n?K(n,p(n))<2?1:r(n)==2?2:a.shift():0,a=[${a1rem.join(',')}])`);
    return lines.join('\n');
  }],
];

for (const [nm, fn] of edits) {
  const ns = fn(origP);
  const st = checkProg(ns);
  if (st !== 'OK') {
    console.log(`${nm.padEnd(48)} FAIL: ${st}`);
    continue;
  }
  const c = idealCost(ns, newTmpl);
  console.log(`${nm.padEnd(48)} len=${ns.length} (${ns.length - origP.length >= 0 ? '+' : ''}${ns.length - origP.length})  cost=${c.toFixed(2)} (${(c - baseC >= 0 ? '+' : '')}${(c - baseC).toFixed(2)} B)`);
}
