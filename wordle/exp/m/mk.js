// Build + verify an entry from a js/steer state (exp/m variants of exp/l/mk.js).
// usage: node mk.js state.json [outprefix]   env: ELS = element list source (default the 2026-12-06 list),
//   POSL=1 + POSORD (replica element order -> real digit order, see core.h), EPS, LRX ("/(3+j)" form), W0
const fs = require('fs'), cp = require('child_process'), path = require('path');
const { build } = require('../../build/build.js');
const W = path.resolve(__dirname, '../..');
const ELS = process.env.ELS || 'c,...s.padStart(4),q,d||c,k,/(.)\\1/.test(s+c)';
function realcode(c) {
  if (!+process.env.POSL) return c;
  const ord = (process.env.POSORD || '0,5,6,7,8').split(',').map(Number), rp = {};
  ord.forEach((e, r) => rp[e] = r); for (let p = 1; p <= 4; p++) rp[p] = ord.length + p - 1;
  let o = 0; for (let e = 0; e < 9; e++) o += (Math.floor(c / 3 ** e) % 3) * 3 ** rp[e]; return o;
}
function tmpl(w) {
  const T = String.fromCharCode(...w.codes.map(realcode)), P = String.fromCharCode(...w.Z);
  const th = (w.th || 6e6).toExponential().replace('+', ''), fmt = x => String(x).replace(/^0\./, '.');
  const O = ((w.O || 297000) / 1000) + 'e3';
  const W0 = w.w0d == 144 ? 'B' : w.w0d, eps = fmt(w.eps ?? .02), lr = w.lr == 1 ? '/++j' : `/(${w.lr}+j)`;
  return `R=i=1;F=(/*DATA*/s,k=0,q)=>{for(c of Y="${w.Y}")E=!k+[d=s.length-4,t=1],x=[..."${T}"].map((e,j)=>(e+=[${ELS}].map((x,i)=>[,x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<${th}&&(R*=B=144,h=h/B|0||(y=(F+0)[C](i++))+(y>>11?${O}:17),X=X*B+--h%B),z="${P}"[C](j),t*=(F[j]=(~~F[e+0]*2**(1-z%8)+.2)/(~~F[e+1]+.9**z*B))**(F[E+j]=F[E+j]||j/${W0}),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=(b-1/t)*(F[j]**${eps}-1)${lr},e+=+b]=-~F[e]),b&&k++|(d?F:console.log)(s+(q=c))};F(X=h='')`;
}
module.exports = { tmpl };
if (require.main === module) {
  let ws = JSON.parse(fs.readFileSync(process.argv[2], 'utf8')); if (!Array.isArray(ws)) ws = [ws];
  const pre = process.argv[3] || path.join(__dirname, 'best');
  let best = null;
  for (const w of ws.slice(0, +(process.env.CNT || 3))) {
    const t = tmpl(w);
    const r = build(t, { Ts: w.th ? [w.th] : undefined });
    if (!r) { console.log('fail'); continue; }
    console.log(`built total=${r.total} (code ${r.code} + payload ${r.payload}, ideal ${r.ideal.toFixed(2)})`);
    if (!best || r.total < best.r.total) best = { r, t };
  }
  if (!best) process.exit(1);
  fs.writeFileSync(pre + '.tmpl.js', best.t); fs.writeFileSync(pre + '.js', best.r.prog);
  const v = cp.execSync(`node ${W}/verifier.js ${W}/wordle.txt ${pre}.js 2>&1`).toString().trim();
  console.log('VERIFY', best.r.total, v.split('\n').slice(-2).join(' | '));
}
