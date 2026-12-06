// Test template variants: exact JS trace ideal (base 142) + exact RegPack packed code size!
const fs = require('fs');
const { pack } = require('../build/pack.js');

const P = fs.readFileSync('src/prog.js', 'utf8');
const baseTmpl = fs.readFileSync('entry.tmpl.js', 'utf8').replace(/\n$/, '');

function evalTmpl(name, tmpl, beam = 32) {
  const DEC = /([a-zA-Z])=\(b=X<\(y=\1(\*p|\/(\+\+t))(\|0|\|1)\)\)\?y:\(X-=y,\1-y\)/;
  const RN = /for\(([^;]*);([a-zA-Z])<(\d+e\d+);\2\*=(14[124])\)(h=(?:h\/14[124]\|0)?\|\|.*?,X=X\*14[124]\+--h%14[124](?:,h=h\/14[124]\|0)?);/;
  const d = tmpl.match(DEC), r = tmpl.match(RN);
  if (!d || !r) { console.log(name, 'PATTERN ERR'); return; }

  const bits = [];
  for (const ch of P) { const v = ch.charCodeAt(); for (let k = 6; k >= 0; k--) bits.push(v >> k & 1); }
  const Q = [];
  const pExpr = d[2] === '*p' ? 'p' : '(1/++t)';
  const traced = tmpl
    .replace(DEC, `(b=!!T[I++],Q.push(${pExpr}),b)`)
    .replace(RN, (m, a) => a + ';')
    .replace(/eval\(s\)(\}?)$/, 'OUT(s)$1')
    .replace(/LEN/g, P.length - 1);
  let got;
  const t0 = Date.now();
  // Note: in trace mode, i doesn't increment in RN! If template uses i in LR, simulate i!
  new Function('T', 'Q', 'OUT', 'var I=0;' + traced)(bits, Q, s => got = s);
  const dt = Date.now() - t0;
  if (got !== P || Q.length !== bits.length) { console.log(name, 'TRACE MISMATCH'); return; }
  const B = +r[4];
  let ideal = 0;
  for (let j = 0; j < Q.length; j++) ideal -= Math.log2(bits[j] ? Q[j] : 1 - Q[j]);
  const idealB = ideal / Math.log2(B);

  const prog = tmpl.replace(/LEN/g, P.length - 1);
  const k = prog.indexOf('*/0;') + 4;
  const code = prog.slice(k);
  const pc = pack(code, beam);
  const estTotal = 11 + pc.length + idealB;
  console.log(`${name.padEnd(34)} raw=${code.length} packed=${pc.length} ideal=${idealB.toFixed(2)} est=${estTotal.toFixed(2)} (${dt}ms)`);
}

evalTmpl('baseline', baseTmpl);

// 1. q.push(1)^p variants!
const variants = [
  ['push1 p=.3 a=.1', baseTmpl.replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(1)**.3)')],
  ['push1 p=.3 a=.1 lm=.9', baseTmpl.replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(1)**.3)').replace('.92', '.9')],
  ['push1 p=.3 a=.09 lm=.9', baseTmpl.replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(1)**.3)').replace('-.1', '-.09').replace('.92', '.9')],
  ['push1 p=.3 a=.08 lm=.9', baseTmpl.replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(1)**.3)').replace('-.1', '-.08').replace('.92', '.9')],
  ['push1 p=.25 a=.06 lm=.9', baseTmpl.replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(1)**.25)').replace('-.1', '-.06').replace('.92', '.9')],
  ['push1 p=.2 a=.04 lm=.9', baseTmpl.replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(1)**.2)').replace('-.1', '-.04').replace('.92', '.9')],
  ['push1 p=.35 a=.15 lm=.9', baseTmpl.replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(1)**.35)').replace('-.1', '-.15').replace('.92', '.9')],
  ['push1 p=.3 a=.12 lm=.9', baseTmpl.replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(1)**.3)').replace('-.1', '-.12').replace('.92', '.9')],
  ['push1 p=.3 a=.1 lm=.9 +w4=A2', baseTmpl
    .replace('[-o,d,[,A.slice(-2),o]]', '[-o,d,[c=A.slice(-2),o],[c]]')
    .replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(1)**.3)')
    .replace('.08', '.06').replace('.92', '.9')],
  ['push1 p=.3 a=.1 lm=.9 +w4=A2(b)', baseTmpl
    .replace('[-o,d,[,A.slice(-2),o]]', '[-o,d,[,c=A.slice(-2),o],[,c]]')
    .replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(1)**.3)')
    .replace('.08', '.06').replace('.92', '.9')],
  ['push(0) p=.3 a=.1 lm=.9', baseTmpl.replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(0)**.3)').replace('.92', '.9')],
  ['push(b) p=.3 a=.1 lm=.9', baseTmpl.replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(b)**.3)').replace('.92', '.9')],
  ['push(q) p=.3 a=.1 lm=.9', baseTmpl.replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(q)**.3)').replace('.92', '.9')],
  // Also test s.length^p (which DOES work in trace mode AND exact mode!)
  ['s.length p=.2 a=.04 lm=.9', baseTmpl.replace('/9', '/s.length**.2').replace('-.1', '-.04').replace('.92', '.9')],
  ['(s.length) p=.3 a=.08', baseTmpl.replace('/9', '/(9+s.length/800)').replace('.92', '.9')],
  // Test q.push(1) linear: 6+q.push(1)/1e3
  ['push1 lin 6+L/1e3 lm=.9', baseTmpl.replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/(6+q.push(1)/1e3))').replace('.92', '.9')],
  // Test no R temp var! w.map(q=>q[j]-=(b-1/t)*q[j]/...) -> wait q shadows outer q!
  // Test R=(b-1/t)*q[j] vs inlining?
];

for (const [name, t] of variants) evalTmpl(name, t);
