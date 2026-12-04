const fs = require('fs');
const P = fs.readFileSync('src/prog.js', 'utf8');
const baseTmpl = fs.readFileSync('entry.tmpl.js', 'utf8').trim();
const bits = [];
for (const ch of P) { const v = ch.charCodeAt(); for (let k = 6; k >= 0; k--) bits.push(v >> k & 1); }

function evalTmpl(name, tmpl) {
  const DEC = /e=\(b=X<\(y=e\/(\+\+t)(\|0|\|1)\)\)\?y:\(X-=y,e-y\)/;
  const RN = /for\(([^;]*);e<(\d+e\d+);e\*=(?:B=)?(14[124])\)(h=.*?,X=X\*(?:B|14[124])\+--h%(?:B|14[124]));/;
  const d = tmpl.match(DEC), r = tmpl.match(RN);
  if (!d || !r) { console.log(name, 'PARSE FAIL'); return; }
  const B = +r[3];
  const traced = tmpl
    .replace(DEC, '(b=!!T[I++],Q.push(1/++t),b)')
    .replace(RN, (m, a) => a + ';')
    .replace(/eval\(s\)$/, 'OUT(s)')
    .replace(/LEN/g, P.length - 1);
  const Q = [];
  let got;
  new Function('T', 'Q', 'OUT', 'var I=0;' + traced)(bits, Q, s => got = s);
  if (got !== P || Q.length !== bits.length) { console.log(name, 'TRACE MISMATCH'); return; }
  let ideal = 0;
  for (let j = 0; j < Q.length; j++) ideal -= Math.log2(bits[j] ? Q[j] : 1 - Q[j]);
  const idealB = ideal / Math.log2(B);
  const code = tmpl.slice(tmpl.indexOf('*/0;') + 4).replace(/LEN/g, P.length - 1);
  console.log(`${name.padEnd(28)}: ideal=${idealB.toFixed(2)} raw=${code.length}`);
}

evalTmpl('baseline', baseTmpl);
for (const exp of ['.01', '.011', '.012', '.013', '.009']) {
  evalTmpl(`no-/9 exp=${exp}`, baseTmpl.replace('1-c**-.1', `1-c**-${exp}`).replace('*q[j]/9', '*q[j]'));
}
evalTmpl('B=142', baseTmpl.replace('e*=142)h=h/142|0||15+(g+0).charCodeAt(i++),X=X*142+--h%142', 'e*=B=142)h=h/B|0||15+(g+0).charCodeAt(i++),X=X*B+--h%B'));
for (const k of [4, 5, 6, 7]) {
  evalTmpl(`per-ctx /(${k}+j) -.1`, baseTmpl.replace('*q[j]/9', `*q[j]/(${k}+j)`));
}
evalTmpl('init j/60', baseTmpl.replace('x.map((c,j)=>.08)', 'x.map((c,j)=>j/60)'));
evalTmpl('init j/80', baseTmpl.replace('x.map((c,j)=>.08)', 'x.map((c,j)=>j/80)'));
