// Build + verify entries from a steer wins file (or a state file).
// usage: node mk.js wins.json [count=3] [outprefix=best]   -> writes <outprefix>.tmpl.js/.js of the smallest verified build
const fs = require('fs'), cp = require('child_process'), path = require('path');
const { build } = require('../../build/build.js');
const W = path.resolve(__dirname, '../..');
function tmpl(w) {
  const T = String.fromCharCode(...w.codes), P = String.fromCharCode(...w.Z);
  const th = (w.th || 9e6).toExponential().replace('+', ''), O = ((w.O || 297000) / 1000) + 'e3';
  const fmt = x => String(x).replace(/^0\./, '.');
  const a0 = w.a0m == 1 ? `${w.a0o == 1 ? '-~j' : 'j'}/${w.a0d}` : w.a0m == 2 ? `z/${w.a0d}` : fmt(w.a0 ?? .2), eps = fmt(w.eps ?? .02);
  if (w.lrd || w.lrm || w.w0m) throw 'variant not supported in tmpl yet';
  const K = w.a1c == 144 ? 'B' : w.a1c, W0 = w.w0d == 144 ? 'B' : w.w0d;
  const mix2 = +(w.mix2 ?? process.env.MIX2 ?? 0), mr = fmt(w.mix2r ?? process.env.MIX2R ?? .3);
  const G = mix2 == 1 ? 'c' : mix2 == 7 ? 'c+!k' : null;
  const wr = G ? `((F[E+j]=F[E+j]||j/${W0})+(F[${G}+j]=F[${G}+j]||0))` : `(F[E+j]=F[E+j]||j/${W0})`;
  const upd = G ? `F[E+j]-=v=(b-1/t)*(F[j]**${eps}-1)LRX,F[${G}+j]-=v*${mr}` : `F[E+j]-=(b-1/t)*(F[j]**${eps}-1)LRX`;
  const ratio = w.a0m == 3 ? `(~~F[e+0]+${a0})*2**(1-z%8)/(~~F[e+1]+.9**z*${K})` : `(~~F[e+0]*2**(1-z%8)+${a0})/(~~F[e+1]+.9**z*${K})`;
  return `R=i=1;F=(/*DATA*/s,k=0,q)=>{for(c of Y="${w.Y}")E=!k+[d=s.length-4,t=1${w.esel==2?',c':w.esel==3?',q':''}],x=[..."${T}"].map((e,j)=>(e+=[c,...s.padStart(4),q,d||c,k,/(.)\\1/.test(s+c)].map((x,i)=>[,x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<${th}&&(R*=B=144,h=h/B|0||(y=(F+0)[C](i++))+(y>>11?${O}:17),X=X*B+--h%B),z="${P}"[C](j),t*=(F[j]=${ratio})**${wr},e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[${upd.replace("LRX", w.lr==1?"/++j":`/(${w.lr}+j)`)},e+=+b]=-~F[e]),b&&k++|(d?F:console.log)(s+(q=c))};F(X=h='')`;
}
module.exports = { tmpl };
if (require.main === module) {
  let ws = JSON.parse(fs.readFileSync(process.argv[2], 'utf8')); if (!Array.isArray(ws)) ws = [ws];
  const cnt = +(process.argv[3] || 3), pre = process.argv[4] || path.join(__dirname, 'best');
  let best = null;
  for (const w of ws.slice(0, cnt)) {
    const t = tmpl(w);
    const r = build(t, { Ts: w.th ? [w.th] : undefined });
    if (!r) { console.log('fail', w.total, w.th, w.O); continue; }
    console.log(`built total=${r.total} (code ${r.code} + payload ${r.payload}, ideal ${r.ideal.toFixed(2)}) predicted ${w.total}`);
    if (!best || r.total < best.r.total) best = { r, t };
  }
  if (!best) process.exit(1);
  fs.writeFileSync(pre + '.tmpl.js', best.t); fs.writeFileSync(pre + '.js', best.r.prog);
  const v = cp.execSync(`node ${W}/verifier.js ${W}/wordle.txt ${pre}.js 2>&1`).toString().trim();
  console.log('VERIFY', best.r.total, v.split('\n').slice(-2).join(' | '));
}
