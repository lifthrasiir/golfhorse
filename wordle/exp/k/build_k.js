// Build exact entry from wins_k1.json using deferred-h template and verify!
const fs = require('fs');
const cp = require('child_process');
const { build } = require('../../build/build.js');

const winsPath = process.argv[2] || '/Users/senokay/Works/git/golfhorse/wordle/exp/k/wins_k1.json';
const outTmpl = process.argv[3] || '/Users/senokay/Works/git/golfhorse/wordle/exp/k/best_k1.tmpl.js';
const outJs = process.argv[4] || '/Users/senokay/Works/git/golfhorse/wordle/exp/k/best_k1.js';

const wins = JSON.parse(fs.readFileSync(winsPath, 'utf8'));

function makeTmpl(w, deferred) {
  const T = String.fromCharCode(...w.codes);
  const P = String.fromCharCode(...w.Z);
  const thStr = w.th.toExponential().replace('+', '');
  const rn = deferred
    ? `R<${thStr}&&(R*=B=144,h=h/B|0||(y=(F+0)[C](i++))+(y>>11?${w.O}:17),X=X*B+--h%B)`
    : `R<${thStr}&&(R*=B=144,h=h||(y=(F+0)[C](i++))+(y>>11?${w.O}:17),X=X*B+--h%B,h=h/B|0)`;
  return `R=i=1;F=(/*DATA*/s,k=0,q)=>{for(c of Y="${w.Y}")E=!k+[d=s.length-4,t=1],x=[..."${T}"].map((e,j)=>(e+=[c,...s.padStart(4),q,d||c,k,/(.)\\1/.test(s+c)].map((x,i)=>[,x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),${rn},z="${P}"[C](j),t*=(F[j]=(~~F[e+0]*2**(1-z%8)+.2)/(~~F[e+1]+.9**z*${w.a1c}))**(F[E+j]=F[E+j]||j/${w.w0d}),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=(b-1/t)*(F[j]**.02-1)/(${w.lr}+j),e+=+b]=-~F[e]),b&&k++|(d?F:console.log)(s+(q=c))};F(X=h='')`;
}

let best = null;
for (const w of wins.slice(0, 5)) {
  const tOld = makeTmpl(w, false);
  const tDef = makeTmpl(w, true);
  const r = build(tOld, { Ts: [w.th] });
  if (!r) { console.log('fail', w.total); continue; }
  // Extract exact payload and splice into deferred-h template (identical digit stream!)
  const payload = r.prog.slice(r.prog.indexOf('/*') + 2, r.prog.indexOf('*/'));
  const progDef = tDef.replace('DATA', () => payload);
  if (Buffer.from(progDef, 'utf8').toString('utf8') !== progDef) throw new Error('Invalid UTF-8');
  const totDef = Buffer.byteLength(progDef, 'utf8');
  const codeDef = Buffer.byteLength(tDef, 'utf8') - 4;
  console.log(`WIN: total=${totDef} (code=${codeDef} + payload=${r.payload}, ideal=${r.ideal.toFixed(2)}) th=${w.th} O=${w.O} K=${w.a1c} w0=${w.w0d} lr=${w.lr}`);
  if (!best || totDef < best.total) {
    best = { total: totDef, code: codeDef, payload: r.payload, ideal: r.ideal, tmpl: tDef, prog: progDef, w };
  }
}
if (!best) throw new Error('No build succeeded');
fs.writeFileSync(outTmpl, best.tmpl);
fs.writeFileSync(outJs, best.prog);
console.log('Wrote', outTmpl, 'and', outJs, 'total=', best.total);
const v = cp.execSync(`node /Users/senokay/Works/git/golfhorse/wordle/verifier.js /Users/senokay/Works/git/golfhorse/wordle/wordle.txt ${outJs} 2>&1`).toString().trim();
console.log('VERIFIER:', v, 'bytes:', Buffer.byteLength(fs.readFileSync(outJs)));
