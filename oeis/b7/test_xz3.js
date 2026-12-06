// Benchmark the top w=[...x,...z] + g[[j,c]] templates in exact JS + RegPack!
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
  console.log(`${name.padEnd(44)} raw=${code.length} packed=${pc.length} ideal=${idealB.toFixed(2)} est=${estTotal.toFixed(2)} (${dt}ms)`);
}

evalTmpl('baseline', baseTmpl);

function makeXZ(zRepl, lr, ini='.01', alpha='.1', keyExpr='[j,c]', wm='.8', lm='.92') {
  return baseTmpl
    .replace('a=A.slice(-4),a[3]+D', zRepl)
    .replace('[-o,d,[,A.slice(-2),o]].map((c,j)=>g[c]=g[c]||', `[...x,...z].map((c,j)=>g[${keyExpr}]=g[${keyExpr}]||`)
    .replace('/9,', `/${lr},`)
    .replace('.08', ini)
    .replace('-.1', `-${alpha}`)
    .replace('*.8', `*${wm}`)
    .replace('.92', lm);
}

evalTmpl('A1+D (a=A.sl(-1),a,a+D,D) lr=60', makeXZ('A.slice(-4),a=A.slice(-1),a+D,D', 60, '.008'));
evalTmpl('A1+D (a=A.sl(-1),a,a+D,D) lr=60 ini=.01', makeXZ('A.slice(-4),a=A.slice(-1),a+D,D', 60, '.01'));
evalTmpl('A1+D (a[3],a[3]+D,D) lr=60 ini=.01', makeXZ('a=A.slice(-4),a[3],a[3]+D,D', 60, '.01'));
evalTmpl('A1+D (a[3],a[3]+D,D) lr=60 ini=.008', makeXZ('a=A.slice(-4),a[3],a[3]+D,D', 60, '.008'));
evalTmpl('A1+A2+D (A1,A2,A1+D,D) lr=70 ini=.01', makeXZ('A.slice(-4),A.slice(-2),a=A.slice(-1),a+D,D', 70, '.01'));
evalTmpl('A1+A2+D (A1,A2,A1+D,D) lr=70 ini=.008', makeXZ('A.slice(-4),A.slice(-2),a=A.slice(-1),a+D,D', 70, '.008'));
evalTmpl('A1+A2+D (a[3],A2,a[3]+D,D) lr=70 ini=.01', makeXZ('a=A.slice(-4),a[3],A.slice(-2),a[3]+D,D', 70, '.01'));
evalTmpl('A1+A2+D (a[3],A2,a[3]+D,D) lr=70 ini=.008', makeXZ('a=A.slice(-4),a[3],A.slice(-2),a[3]+D,D', 70, '.008'));
evalTmpl('A1+A2+D+s6 lr=80 ini=.008', makeXZ('A.slice(-4),A.slice(-2),s.slice(-6),a=A.slice(-1),a+D,D', 80, '.008'));
evalTmpl('A1+A2+D+s6 lr=80 ini=.01', makeXZ('A.slice(-4),A.slice(-2),s.slice(-6),a=A.slice(-1),a+D,D', 80, '.01'));
evalTmpl('A1+D+s6 lr=70 ini=.01', makeXZ('A.slice(-4),s.slice(-6),a=A.slice(-1),a+D,D', 70, '.01'));
// Test keyExpr: [j,c] vs j+[,c] vs c+[,j]
evalTmpl('A1+A2+D key=j+[,c] lr=70 ini=.01', makeXZ('A.slice(-4),A.slice(-2),a=A.slice(-1),a+D,D', 70, '.01', '.1', 'j+[,c]'));
evalTmpl('A1+A2+D key=[,j,c] lr=70 ini=.01', makeXZ('A.slice(-4),A.slice(-2),a=A.slice(-1),a+D,D', 70, '.01', '.1', '[,j,c]'));
// Test single-digit lr by scaling alpha! lr=9, alpha=.015 (Wait: lr=9 saves 1 byte vs lr=70!)
evalTmpl('A1+A2+D lr=9 al=.014 ini=.01', makeXZ('A.slice(-4),A.slice(-2),a=A.slice(-1),a+D,D', 9, '.01', '.014'));
evalTmpl('A1+A2+D lr=9 al=.015 ini=.01', makeXZ('A.slice(-4),A.slice(-2),a=A.slice(-1),a+D,D', 9, '.01', '.015'));
evalTmpl('A1+D lr=9 al=.016 ini=.01', makeXZ('A.slice(-4),a=A.slice(-1),a+D,D', 9, '.01', '.016'));
// Test lr=70 al=.12 wm=.82 lm=.93
evalTmpl('A1+A2+D lr=85 al=.12 wm=.82 lm=.93', makeXZ('A.slice(-4),A.slice(-2),a=A.slice(-1),a+D,D', 85, '.008', '.12', '[j,c]', '.82', '.93'));
evalTmpl('A1+D lr=70 al=.12 wm=.82 lm=.93', makeXZ('A.slice(-4),a=A.slice(-1),a+D,D', 70, '.008', '.12', '[j,c]', '.82', '.93'));
