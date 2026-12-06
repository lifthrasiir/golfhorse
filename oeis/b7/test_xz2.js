// Test exact packed + ideal for w=[...x,...z] with a[3], A2, [a[3],D] vs g[c=[j,c]]!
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
  console.log(`${name.padEnd(42)} raw=${code.length} packed=${pc.length} ideal=${idealB.toFixed(2)} est=${estTotal.toFixed(2)} (${dt}ms)`);
}

evalTmpl('baseline', baseTmpl);

// 1. base10 + [a[3],D] + w=[...x,...z] (NO g[c=[j,c]]!)
evalTmpl('base10 [a[3],D] [...x,...z] lr=40', baseTmpl
  .replace('a[3]+D', '[a[3],D]')
  .replace('[-o,d,[,A.slice(-2),o]]', '[...x,...z]')
  .replace('/9,', '/40,').replace('.08', '.01'));

// 2. base10 + a[3] + [a[3],D] + w=[...x,...z]
evalTmpl('base10+a[3] [a[3],D] lr=50', baseTmpl
  .replace('a[3]+D', 'a[3],[a[3],D]')
  .replace('[-o,d,[,A.slice(-2),o]]', '[...x,...z]')
  .replace('/9,', '/50,').replace('.08', '.01'));

// 3. base10 + a[3] + g[c=[j,c]]
evalTmpl('base10+a[3] g[c=[j,c]] lr=50', baseTmpl
  .replace('a[3]+D', 'a[3],a[3]+D')
  .replace('[-o,d,[,A.slice(-2),o]].map((c,j)=>g[c]=g[c]||', '[...x,...z].map((c,j)=>g[c=[j,c]]=g[c]||')
  .replace('/9,', '/50,').replace('.08', '.01'));

// 4. base10 + a[3] + A2 + [a[3],D] + w=[...x,...z]
evalTmpl('base10+a[3]+A2 [a[3],D] lr=60', baseTmpl
  .replace('a[3]+D', 'a[3],A.slice(-2),[a[3],D]')
  .replace('[-o,d,[,A.slice(-2),o]]', '[...x,...z]')
  .replace('/9,', '/60,').replace('.08', '.01'));

// 5. base10 + a[3] + A2 + g[c=[j,c]]
evalTmpl('base10+a[3]+A2 g[c=[j,c]] lr=60', baseTmpl
  .replace('a[3]+D', 'a[3],A.slice(-2),a[3]+D')
  .replace('[-o,d,[,A.slice(-2),o]].map((c,j)=>g[c]=g[c]||', '[...x,...z].map((c,j)=>g[c=[j,c]]=g[c]||')
  .replace('/9,', '/60,').replace('.08', '.01'));

// 6. base10 + A.slice(-1) + A.slice(-1)+D (no a[3] needed!)
evalTmpl('base10+A1 A1+D lr=50', baseTmpl
  .replace('a=A.slice(-4),a[3]+D', 'A.slice(-4),a=A.slice(-1),a+D')
  .replace('[-o,d,[,A.slice(-2),o]]', '[...x,...z]')
  .replace('/9,', '/50,').replace('.08', '.01'));

// 7. base10 + A1 + A2 + A1+D
evalTmpl('base10+A1+A2 A1+D lr=60', baseTmpl
  .replace('a=A.slice(-4),a[3]+D', 'A.slice(-4),A.slice(-2),a=A.slice(-1),a+D')
  .replace('[-o,d,[,A.slice(-2),o]]', '[...x,...z]')
  .replace('/9,', '/60,').replace('.08', '.01'));

// 8. base10 + a[3] + D + [a[3],D]
evalTmpl('base10+a[3]+D [a[3],D] lr=60', baseTmpl
  .replace('a[3]+D', 'a[3],D,[a[3],D]')
  .replace('[-o,d,[,A.slice(-2),o]]', '[...x,...z]')
  .replace('/9,', '/60,').replace('.08', '.01'));
