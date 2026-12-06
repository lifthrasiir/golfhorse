// Test w=[...x,...z] and fast/short subsets in EXACT JS with RegPack + runtime!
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

// 1. [...x,...z] directly (check collisions & lr!)
for (const lr of [30, 40, 50, 60, 80, 99]) {
  const t = baseTmpl
    .replace('[-o,d,[,A.slice(-2),o]]', '[...x,...z]')
    .replace('/9,', `/${lr},`)
    .replace('.08', '.01');
  evalTmpl(`[...x,...z] lr=${lr} ini=.01`, t);
}

// 2. [...x,...z] with collision-free z keys: [...x,...z.map((c,j)=>j+c)]
for (const lr of [40, 60, 80]) {
  const t = baseTmpl
    .replace('[-o,d,[,A.slice(-2),o]]', '[...x,...z.map((c,j)=>j+c)]')
    .replace('/9,', `/${lr},`)
    .replace('.08', '.01');
  evalTmpl(`[...x,...z.map(j+c)] lr=${lr} ini=.01`, t);
}

// 3. [...x,...z] with [,c] prefix inside w.map! Wait: w=[...x,...z].map((c,j)=>g[[j,c]]=...)!!
// OH!! g[[j,c]] MAKES EVERY SINGLE WEIGHT SET 100% COLLISION FREE FOR ONLY +4 CHARS!!
for (const lr of [40, 50, 60, 80]) {
  const t = baseTmpl
    .replace('[-o,d,[,A.slice(-2),o]].map((c,j)=>g[c]=g[c]||', '[...x,...z].map((c,j)=>g[[j,c]]=g[[j,c]]||')
    .replace('/9,', `/${lr},`)
    .replace('.08', '.01');
  evalTmpl(`[...x,...z] g[[j,c]] lr=${lr}`, t);
}

// 4. Faster 5-weight-set: [x[0],d,x[6],x[7],z[5]]
for (const lr of [15, 20]) {
  const t = baseTmpl
    .replace('[-o,d,[,A.slice(-2),o]]', '[-o,d,x[6],x[7],z[5]]')
    .replace('/9,', `/${lr},`)
    .replace('.08', '.05');
  evalTmpl(`[-o,d,x[6],x[7],z[5]] lr=${lr}`, t);
}

// 5. Also test: [-o,d,[A.slice(-2),o],[,A.slice(-3)],x[7]] (5 sets!)
for (const lr of [15, 20]) {
  const t = baseTmpl
    .replace('[-o,d,[,A.slice(-2),o]]', '[-o,d,[A.slice(-2),o],[,A.slice(-3)],x[7]]')
    .replace('/9,', `/${lr},`)
    .replace('.08', '.05');
  evalTmpl(`[-o,d,[A2,o],[,A3],x[7]] lr=${lr}`, t);
}
