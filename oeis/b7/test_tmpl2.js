// Test exact packed + ideal for new adaptive LR + weight-set & decoder-golf variants!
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
  console.log(`${name.padEnd(40)} raw=${code.length} packed=${pc.length} ideal=${idealB.toFixed(2)} est=${estTotal.toFixed(2)} (${dt}ms)`);
}

evalTmpl('baseline', baseTmpl);

// Test D golf on baseline!
evalTmpl('golf: D-=o-168?o==169:-1', baseTmpl.replace('D-=(o==169)-(o==168)', 'D-=o-168?o==169:-1'));
evalTmpl('golf: [,A.slice(-2),o]->[A.slice(-2),o]', baseTmpl.replace('[,A.slice(-2),o]', '[A.slice(-2),o]'));

// Test [-o,d,[a,o],[z[7],o]] + push(1)^.3!
const v1 = baseTmpl
  .replace('[-o,d,[,A.slice(-2),o]]', '[-o,d,[a,o],[z[7],o]]')
  .replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(1)**.3)')
  .replace('.08', '.06')
  .replace('.92', '.9');
evalTmpl('[a,o],[z[7],o] p=.3 a=.1', v1);
evalTmpl('[a,o],[z[7],o] p=.3 a=.07', v1.replace('-.1', '-.07'));
evalTmpl('[a,o],[z[7],o] p=.3 a=.08', v1.replace('-.1', '-.08'));
evalTmpl('[a,o],[z[7],o] p=.25 a=.05', v1.replace('**.3', '**.25').replace('-.1', '-.05'));
evalTmpl('[a,o],[z[7],o] p=.25 a=.06', v1.replace('**.3', '**.25').replace('-.1', '-.06'));

// Also test [a,o],[a[3]+D,o] (reuses a[3]+D token?!)
const v1b = baseTmpl
  .replace('[-o,d,[,A.slice(-2),o]]', '[-o,d,[a,o],[a[3]+D,o]]')
  .replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(1)**.3)')
  .replace('.08', '.06')
  .replace('.92', '.9');
evalTmpl('[a,o],[a[3]+D,o] p=.3 a=.07', v1b.replace('-.1', '-.07'));

// Test [-o,d,[c=A.slice(-2),o],[,c]] + push(1)^p!
const v2 = baseTmpl
  .replace('[-o,d,[,A.slice(-2),o]]', '[-o,d,[c=A.slice(-2),o],[,c]]')
  .replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(1)**.3)')
  .replace('.08', '.06')
  .replace('.92', '.9');
evalTmpl('[c=A2,o],[,c] p=.3 a=.07', v2.replace('-.1', '-.07'));
evalTmpl('[c=A2,o],[,c] p=.3 a=.08', v2.replace('-.1', '-.08'));
evalTmpl('[c=A2,o],[,c] p=.25 a=.05', v2.replace('**.3', '**.25').replace('-.1', '-.05'));

// Test [-o,d,[A.slice(-2),o],[,A.slice(-2)]] (reuses A.slice(-2)!)
const v2b = baseTmpl
  .replace('[-o,d,[,A.slice(-2),o]]', '[-o,d,[A.slice(-2),o],[,A.slice(-2)]]')
  .replace('/9,w.map(q=>q[j]-=R)', ',w.map(q=>q[j]-=R/q.push(1)**.3)')
  .replace('.08', '.06')
  .replace('.92', '.9');
evalTmpl('[A2,o],[,A2] p=.3 a=.07', v2b.replace('-.1', '-.07'));
evalTmpl('[A2,o],[,A2] p=.25 a=.05', v2b.replace('**.3', '**.25').replace('-.1', '-.05'));

// Test [-o,d,[A.slice(-2),o],[,A.slice(-2)]] + D golf!
evalTmpl('[A2,o],[,A2] p=.3 a=.07 +Dgolf', v2b.replace('-.1', '-.07').replace('D-=(o==169)-(o==168)', 'D-=o-168?o==169:-1'));
