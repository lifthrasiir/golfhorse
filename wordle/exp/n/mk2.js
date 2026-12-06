// Build + verify an entry from a steer2 wins file (supports O=29e4/3e5/296e3, HK=2/3, R0=1..9)
const fs = require('fs'), cp = require('child_process'), path = require('path');
const { build } = require('../../build/build.js');
const W = path.resolve(__dirname, '../..');

function fmtO(O) {
  if (O === 290000) return '29e4';
  if (O === 300000) return '3e5';
  if (O % 1000 === 0) return (O / 1000) + 'e3';
  return String(O);
}

function tmpl(w) {
  const T = String.fromCharCode(...w.codes), P = String.fromCharCode(...w.Z);
  const th = (w.th || 6e6).toExponential().replace('+', '');
  const fmt = x => String(x).replace(/^0\./, '.');
  const O = fmtO(w.O || 290000);
  const W0 = w.w0d == 144 ? 'B' : w.w0d;
  const eps = fmt(w.eps ?? .02);
  const lr = w.lr == 1 ? '/++j' : `/(${w.lr}+j)`;
  const hk = w.HK || 2, r0 = w.R0 || 1;
  const head = hk === 3 ? `R=${r0};` : `R=i=1;`;
  const call = hk === 3 ? `F(X=h=i='')` : `F(X=h='')`;
  return `${head}F=(/*DATA*/s,k=0,q)=>{for(c of Y="${w.Y}")E=!k+[d=s.length-4,t=1],x=[..."${T}"].map((e,j)=>(e+=[c,...s.padStart(4),q,d||c,k,/(.)\\1/.test(s+c)].map((x,i)=>[,x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<${th}&&(R*=B=144,h=h/B|0||(y=(F+0)[C](i++))+(y>>11?${O}:17),X=X*B+--h%B),z="${P}"[C](j),t*=(F[j]=(~~F[e+0]*2**(1-z%8)+.2)/(~~F[e+1]+.9**z*B))**(F[E+j]=F[E+j]||j/${W0}),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=(b-1/t)*(F[j]**${eps}-1)${lr},e+=+b]=-~F[e]),b&&k++|(d?F:console.log)(s+(q=c))};${call}`;
}

module.exports = { tmpl };
if (require.main === module) {
  let ws = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
  if (!Array.isArray(ws)) ws = [ws];
  const pre = process.argv[3] || path.join(__dirname, 'best');
  let best = null;
  for (const w of ws.slice(0, +(process.env.CNT || 3))) {
    const t = tmpl(w);
    const r = build(t, { Ts: w.th ? [w.th] : undefined });
    if (!r) { console.log('fail'); continue; }
    console.log(`built total=${r.total} (code ${r.code} + payload ${r.payload}, ideal ${r.ideal.toFixed(2)}, th=${w.th}, O=${w.O}, HK=${w.HK||2})`);
    if (!best || r.total < best.r.total) best = { r, t };
  }
  if (!best) process.exit(1);
  fs.writeFileSync(pre + '.tmpl.js', best.t);
  fs.writeFileSync(pre + '.js', best.r.prog);
  const v = cp.execSync(`node ${W}/verifier.js ${W}/wordle.txt ${pre}.js 2>&1`).toString().trim();
  console.log('VERIFY', best.r.total, v.split('\n').slice(-2).join(' | '));
}
