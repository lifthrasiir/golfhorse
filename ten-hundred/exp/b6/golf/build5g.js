// node build5.js tmpl.js [out.js]  -- semi-static weights, 7-bit or base-141 reader (encoder ported from ../../pokemon/build/build5.js)
// Templates keep the canonical weight read `(R>>=n,m=X/R|0,X%=R,LEVEL(m))`; the output gets `(X-(X%=R>>=n))/R...`.
const fs=require('fs');process.chdir(__dirname+'/../../..');const {evalT,RN,WR,DEC,W}=require('./sbg.js');const SB=require('./sbg.js');
const golf=t=>t.replace(/\|\|\(R>>=(\d),m=X\/R\|0,X%=R,([^()]*)m([^()]*)\)/,(_,n,a,b)=>'||'+a+'(X-(X%=R>>='+n+'))/R'+b).replace('h=(h/141|0)||','h=h/141|0||');
function pack141(dg){const cs=[];for(let j=dg.length-1;j>=0;){const d=dg[j--];if(d>=13)cs.push(d-13);else{if(j<0)return null;cs.push(141*d+dg[j--]+128)}}return String.fromCharCode(...cs.reverse())}
function build(src,o={}){
  const r=evalT(src,o.opt||{full:1,passes:8,iters:400,pair:1});const P=r.P,tmpl=P.tmpl;
  const B=/R\*=141/.test(tmpl)?141:128,Bn=BigInt(B),R0=/R=i=3/.test(tmpl)?3:1;
  const levExpr=tmpl.match(WR)[2];
  const traced=tmpl.replace(RN,'EV.push(0)').replace(WR,'(m=WT[m],EV.push(-1-m),'+levExpr+')').replace(DEC,'(b=!!T[I++],EV.push([b,++t]))');
  const g=golf(tmpl);function tryLv(LV){const EV=[],out=[];new Function('T','EV','WT','console','var I=0;'+traced)(P.bits,EV,LV,{log:s=>{out.push(s)}});
  if(out.length!==W.length||new Set(out).size!==W.length||!out.every(w=>W.includes(w)))throw 'trace output mismatch';
  var TAIL=g.slice(g.indexOf('DATA')+4).slice(0,24);if(/[^\x00-\x7f]/.test(TAIL))throw 'non-ascii tail';
  function encode(TH){let R=R0,L=0n,D=0;
    for(const e of EV){
      if(e===0){if(R<TH){R*=B;L*=Bn;D++;if(R>=2**31)return null}}
      else if(typeof e=='number'){R>>=P.wb;if(R<1)return null;L+=BigInt((-1-e)*R)}
      else{const y=R/e[1]|0;if(y<1||y>=R)return null;if(e[0])R=y;else{L+=BigInt(y);R-=y}}}
    let V,tl;for(tl=Math.min(TAIL.length,D);tl>=0;tl--){let tv=0n;for(const c of TAIL.slice(0,tl))tv=tv*Bn+BigInt(c.charCodeAt()+(B==141?13:0));
      const M=Bn**BigInt(tl);V=L+(((tv-L)%M)+M)%M;if(V<L+BigInt(R))break}
    if(V>=Bn**BigInt(D))return null;
    const dg=[];for(let j=0;j<D;j++){dg.push(Number(V%Bn));V/=Bn}dg.reverse();dg.length=D-tl;
    return B==141?pack141(dg):String.fromCharCode(...dg)}
  let best=null;
  for(const th of ['9e6','8e6','7e6','6e6','5e6','4e6','3e6','2e6','1e7']){const p=encode(+th);
    if(process.env.DBG)console.error(th,p===null?null:p.length,p&&p.includes("*/"));if(!p||p.includes('*/')||p.endsWith('*'))continue;const n=Buffer.byteLength(p);if(!best||n<best.n)best={n,th,payload:p}}
  return best}
  let best=tryLv(r.levels);
  if(!best){const D=SB.dump(P),k0=D.keys[0],L=[...Array(P.nl)].map((_,i)=>P.lev(i));let cands=[];for(let q=0;q<P.nl;q++){const lv={...r.levels,[k0]:q};const w=D.keys.map(k=>L[lv[k]]);cands.push([SB.cost(D,P,w),q,lv])}cands.sort((a,b)=>a[0]-b[0]);for(const [c,q,lv] of cands){best=tryLv(lv);if(best){console.error('forced first level',q,'cost',c.toFixed(1),'vs',r.data.toFixed(1));break}}}
  if(!best)throw 'no encoding';
  const prog=g.replace(/R<\de\d/,'R<'+best.th).replace('DATA',()=>best.payload);
  const got=[];new Function('console',prog)({log:s=>{got.push(s)}});
  if(got.length!==W.length||new Set(got).size!==W.length||!got.every(w=>W.includes(w)))throw 'SELF-CHECK FAILED '+got.length;
  const total=Buffer.byteLength(prog);return {prog,total,payload:best.n,code:total-best.n,th:best.th,est:r.total,nk:r.nk,B};
}
module.exports={build,golf};
if(require.main===module){const r=build(fs.readFileSync(process.argv[2],'utf8'));if(process.argv[3])fs.writeFileSync(process.argv[3],r.prog);
  console.error('est',r.est.toFixed(1),'payload',r.payload,'code',r.code,'total',r.total,'th',r.th,'base',r.B,'nk',r.nk)}
