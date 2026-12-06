// Test deleting d=, z.map((c,j)=>[j,c]) + x=z.map(c=>[-o,c]), and top z sets!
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
  console.log(`${name.padEnd(46)} raw=${code.length} packed=${pc.length} ideal=${idealB.toFixed(2)} est=${estTotal.toFixed(2)} (${dt}ms)`);
}

function makeClean(zArr, lr, ini='.01', alpha='.1', wm='.8', lm='.92', style='zmap') {
  let t = baseTmpl;
  const zPat = /d=s\.slice\(-1\),z=\[.*?\],o=1/;
  if (style === 'zmap') {
    t = t
      .replace(zPat, `z=[${zArr}].map((c,j)=>[j,c]),o=1`)
      .replace('x=z.map((c,j)=>j+c+o)', 'x=z.map(c=>[-o,c])')
      .replace('w=[-o,d,[,A.slice(-2),o]].map((c,j)=>g[c]=g[c]||x.map((c,j)=>.08))', `w=[...x,...z].map(c=>g[c]=g[c]||x.map(c=>${ini}))`);
  } else if (style === 'zmap_cj') {
    t = t
      .replace(zPat, `z=[${zArr}].map((c,j)=>[j,c]),o=1`)
      .replace('x=z.map((c,j)=>j+c+o)', 'x=z.map((c,j)=>[-o,c])')
      .replace('w=[-o,d,[,A.slice(-2),o]].map((c,j)=>g[c]=g[c]||x.map((c,j)=>.08))', `w=[...x,...z].map((c,j)=>g[c]=g[c]||x.map((c,j)=>${ini}))`);
  } else if (style === 'gjjc') {
    t = t
      .replace(zPat, `z=[${zArr}],o=1`)
      .replace('x=z.map((c,j)=>j+c+o)', 'x=z.map((c,j)=>[j,c,o])')
      .replace('w=[-o,d,[,A.slice(-2),o]].map((c,j)=>g[c]=g[c]||x.map((c,j)=>.08))', `w=[...x,...z].map((c,j)=>g[[j,c]]=g[[j,c]]||x.map((c,j)=>${ini}))`);
  }
  return t.replace('/9,', `/${lr},`).replace('-.1', `-${alpha}`).replace('*.8', `*${wm}`).replace('.92', lm);
}

const z_A1D = `'',s.slice(-1),s.slice(-2),s.slice(-3),s.slice(-5),(A=s.replace(/\\w/g,c=>1/c?0:1)).match(/0*.?.?0*$/),A.slice(-4),A.slice(-8),a=A.slice(-1),a+D,D,s.match(/\\w*$/)`;
const z_A1D_noA = `'',s.slice(-1),s.slice(-2),s.slice(-3),s.slice(-5),(A=s.replace(/\\w/g,c=>1/c?0:1)).match(/0*.?.?0*$/),A.slice(-4),A.slice(-8),A.slice(-1),A.slice(-1)+D,D,s.match(/\\w*$/)`;
const z_A1A2D = `'',s.slice(-1),s.slice(-2),s.slice(-3),s.slice(-5),(A=s.replace(/\\w/g,c=>1/c?0:1)).match(/0*.?.?0*$/),A.slice(-2),A.slice(-4),A.slice(-8),a=A.slice(-1),a+D,D,s.match(/\\w*$/)`;
const z_A1A2D_noA = `'',s.slice(-1),s.slice(-2),s.slice(-3),s.slice(-5),(A=s.replace(/\\w/g,c=>1/c?0:1)).match(/0*.?.?0*$/),A.slice(-1),A.slice(-2),A.slice(-4),A.slice(-8),A.slice(-1)+D,D,s.match(/\\w*$/)`;
const z_A1Ds6 = `'',s.slice(-1),s.slice(-2),s.slice(-3),s.slice(-5),s.slice(-6),(A=s.replace(/\\w/g,c=>1/c?0:1)).match(/0*.?.?0*$/),A.slice(-4),A.slice(-8),a=A.slice(-1),a+D,D,s.match(/\\w*$/)`;
const z_A1A2Ds6 = `'',s.slice(-1),s.slice(-2),s.slice(-3),s.slice(-5),s.slice(-6),(A=s.replace(/\\w/g,c=>1/c?0:1)).match(/0*.?.?0*$/),A.slice(-2),A.slice(-4),A.slice(-8),a=A.slice(-1),a+D,D,s.match(/\\w*$/)`;

evalTmpl('A1+D zmap lr=60', makeClean(z_A1D, 60, '.01', '.1', '.8', '.92', 'zmap'));
evalTmpl('A1+D zmap_cj lr=60', makeClean(z_A1D, 60, '.01', '.1', '.8', '.92', 'zmap_cj'));
evalTmpl('A1+D gjjc (no d=) lr=60', makeClean(z_A1D, 60, '.01', '.1', '.8', '.92', 'gjjc'));
evalTmpl('A1+D noA zmap lr=60', makeClean(z_A1D_noA, 60, '.01', '.1', '.8', '.92', 'zmap'));
evalTmpl('A1+D noA gjjc lr=60', makeClean(z_A1D_noA, 60, '.01', '.1', '.8', '.92', 'gjjc'));
evalTmpl('A1+A2+D zmap lr=70 ini=.01', makeClean(z_A1A2D, 70, '.01', '.1', '.8', '.92', 'zmap'));
evalTmpl('A1+A2+D zmap lr=70 ini=.008', makeClean(z_A1A2D, 70, '.008', '.1', '.8', '.92', 'zmap'));
evalTmpl('A1+A2+D noA zmap lr=70 ini=.008', makeClean(z_A1A2D_noA, 70, '.008', '.1', '.8', '.92', 'zmap'));
evalTmpl('A1+D+s6 zmap lr=70 ini=.01', makeClean(z_A1Ds6, 70, '.01', '.1', '.8', '.92', 'zmap'));
evalTmpl('A1+A2+D+s6 zmap lr=80 ini=.008', makeClean(z_A1A2Ds6, 80, '.008', '.1', '.8', '.92', 'zmap'));
