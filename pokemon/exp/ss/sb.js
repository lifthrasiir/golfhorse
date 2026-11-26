// semi-static weights pipeline: dump -> optimize levels -> trace -> encode
const fs=require('fs');const {bits:mk}=require('../bits.js');const {W}=require('../cm.js');
const RN=/R<(\de\d)&&\(R<<=7,X=X<<7\|\(F\+0\)\.charCodeAt\(i\+\+\)\)/;
const WR=/\(R>>=(\d),m=X\/R\|0,X%=R,([^()]*)\)/;           // weight read; group2 = level expr in m
const KEY=/F\[m=(.*?)\]=F\[m\]\|\|/;
const DEC=/R=\(b=X<\(y=R\/\+\+t\|0\)\)\?y:\(X-=y,R-y\)/;
const bcache={};
function parse(tmpl){tmpl=tmpl.replace(/\n$/,'');
  const ORD=tmpl.match(/"([^"]{30,})"\[/)[1];
  const o={forceM:!/l<0>e/.test(tmpl),rootE:!/e=s&&D/.test(tmpl),lastAsk:!/c<\d\d|\+\+l<\d\d/.test(tmpl)};const bk=ORD+JSON.stringify(o);const bits=bcache[bk]||(bcache[bk]=mk(ORD,o));
  const wb=+tmpl.match(WR)[1],lev=new Function('m','return '+tmpl.match(WR)[2]);
  for(let i=0;i<1<<wb;i++)if(!lev(i))throw 'zero level';return {tmpl,bits,wb,lev,nl:1<<wb};}
// dump: per decision rows of (key, st)
function dump(P){
  const keyExpr=P.tmpl.match(KEY)[1];
  const wm=P.tmpl.match(WR),we=wm.index+wm[0].length;let fac='1';
  if(P.tmpl.substr(we,2)==')*')fac=P.tmpl.slice(we+2,P.tmpl.indexOf('),c))',we));
  let t=P.tmpl.replace(RN,'0').replace(KEY,m=>'LOG(c,'+keyExpr+','+fac+'),'+m).replace(WR,'(1e-9)').replace(DEC,'(b=!!T[I++],END())');
  const rows=[],kid=new Map(),keys=[];let cur=[];
  const LOG=(c,m,f)=>{m=m+'';let id=kid.get(m);if(id===undefined){kid.set(m,id=keys.length);keys.push(m)}cur.push(id,f*Math.log(c[1]/c[0]))};
  const out=[];new Function('T','LOG','END','console','var I=0;'+t)(P.bits,LOG,()=>{rows.push(cur);cur=[]},{log:s=>{out.push(s)}});
  if(out.length!==W.length||new Set(out).size!==W.length||!out.every(w=>W.includes(w)))throw 'dump output mismatch';
  return {rows,keys};}
function cost(D,P,w){let tot=0;const {rows}=D,bits=P.bits;for(let n=0;n<rows.length;n++){const r=rows[n];let dot=0;for(let i=0;i<r.length;i+=2)dot+=w[r[i]]*r[i+1];
    tot+=bits[n]?Math.log1p(Math.exp(-dot)):Math.log1p(Math.exp(dot))}return tot/Math.LN2/7}
function optimize(D,P,o={}){
  const nk=D.keys.length,{rows}=D,bits=P.bits;const w=new Float64Array(nk).fill(.2),m=new Float64Array(nk),v=new Float64Array(nk);
  const CK=o.ckpt||(process.env.SBC?process.env.SBC.split(',').map(Number):[]),snaps=[];const IT=Math.max(o.iters||250,...CK);
  for(let it=1;it<=IT;it++){if(CK.includes(it))snaps.push(Float64Array.from(w));const g=new Float64Array(nk);
    for(let n=0;n<rows.length;n++){const r=rows[n];let dot=0;for(let i=0;i<r.length;i+=2)dot+=w[r[i]]*r[i+1];const d=1/(1+Math.exp(-dot))-bits[n];for(let i=0;i<r.length;i+=2)g[r[i]]+=d*r[i+1]}
    for(let k=0;k<nk;k++){m[k]=.9*m[k]+.1*g[k];v[k]=.999*v[k]+.001*g[k]*g[k];w[k]-=.01*(m[k]/(1-.9**it))/(Math.sqrt(v[k]/(1-.999**it))+1e-8)}}
  if(!CK.length||CK.includes(IT))snaps.push(Float64Array.from(w));const cont=cost(D,P,w);
  let BEST=null;for(const ws of snaps){const r=quantOpt(D,P,o,ws,nk,rows,bits);if(!BEST||r.best<BEST.best)BEST=r}
  const q=BEST.q;let best=BEST.best;
  const lv={};D.keys.forEach((k,i)=>lv[k]=q[i]);
  return {wc:Array.from(w),cont,data:best,side:nk*P.wb/7,total:best+nk*P.wb/7,levels:lv,nk};}
function quantOpt(D,P,o,w,nk,rows,bits){
  // quantize + coordinate descent over levels
  const L=[...Array(P.nl)].map((_,i)=>P.lev(i));const q=Array.from(w,x=>{let b=0;for(let i=1;i<L.length;i++)if(Math.abs(L[i]-x)<Math.abs(L[b]-x))b=i;return b});
  const wq=Float64Array.from(q,i=>L[i]);let best=cost(D,P,wq);
  for(let pass=0;pass<(o.passes??3);pass++){let imp=0;for(let k=0;k<nk;k++){for(const d of (o.full?[-3,-2,-1,1,2,3]:[-1,1])){const ni=q[k]+d;if(ni<0||ni>=L.length)continue;wq[k]=L[ni];const c=cost(D,P,wq);if(c<best-1e-9){best=c;q[k]=ni;imp=1}else wq[k]=L[q[k]]}}if(!imp)break}
  const descend=(q,wq,best)=>{for(let pass=0;pass<(o.passes??3);pass++){let imp=0;for(let k=0;k<nk;k++){for(let ni=0;ni<L.length;ni++){if(ni==q[k])continue;const o0=q[k];wq[k]=L[ni];const c=cost(D,P,wq);if(c<best-1e-9){best=c;q[k]=ni;imp=1}else wq[k]=L[o0]}}if(!imp)break}return best};
  let seed=12345;const rnd=()=>(seed=seed*1103515245+12345>>>0)/4294967296;
  for(let r=0;r<(o.restarts??+(process.env.SBR||0));r++){const q2=q.slice();for(let k=0;k<nk;k++)if(rnd()<.25)q2[k]=Math.max(0,Math.min(L.length-1,q2[k]+(rnd()<.5?-1:1)));
    const wq2=Float64Array.from(q2,i=>L[i]);const b2=descend(q2,wq2,cost(D,P,wq2));if(b2<best-1e-9){best=b2;for(let k=0;k<nk;k++){q[k]=q2[k];wq[k]=wq2[k]}}}
  if(o.anneal??+(process.env.SBA||0)){ // incremental annealing on quantized levels
    const nr=rows.length,dot=new Float64Array(nr);const per=[...Array(nk)].map(()=>new Map());
    for(let n=0;n<nr;n++){const r=rows[n];for(let i=0;i<r.length;i+=2){const m=per[r[i]];m.set(n,(m.get(n)||0)+r[i+1])}}
    const PR=per.map(m=>({ix:Int32Array.from(m.keys()),st:Float64Array.from(m.values())}));
    const f=(n,d)=>bits[n]?Math.log1p(Math.exp(-d)):Math.log1p(Math.exp(d));
    const NSEED=o.seeds??+(process.env.SBS||1);for(let sd=0;sd<NSEED;sd++){
    const qq=q.slice();for(let n=0;n<nr;n++){const r=rows[n];let d=0;for(let i=0;i<r.length;i+=2)d+=L[qq[r[i]]]*r[i+1];dot[n]=d}
    let cur=0;for(let n=0;n<nr;n++)cur+=f(n,dot[n]);let bestc=cur,bq=qq.slice();
    const delta=(k,dw)=>{const {ix,st}=PR[k];let c=0;for(let i=0;i<ix.length;i++){const n=ix[i];c+=f(n,dot[n]+dw*st[i])-f(n,dot[n])}return c};
    const apply=(k,dw)=>{const {ix,st}=PR[k];for(let i=0;i<ix.length;i++)dot[ix[i]]+=dw*st[i]};
    let seed=777+sd*7919;const rnd=()=>(seed=seed*1103515245+12345>>>0)/4294967296;
    const NS=o.anneal??+process.env.SBA;const T0=+(process.env.T0||5),T1=+(process.env.T1||.01);
    for(let it=0;it<NS;it++){const T=T0*(T1/T0)**(it/NS);const k=rnd()*nk|0;const ni=rnd()*L.length|0;if(ni==qq[k])continue;const dw=L[ni]-L[qq[k]];const dc=delta(k,dw);
      if(dc<0||rnd()<Math.exp(-dc/T)){apply(k,dw);qq[k]=ni;cur+=dc;if(cur<bestc-1e-9){bestc=cur;bq=qq.slice()}}}
    // final greedy from best
    for(let n=0;n<nr;n++){const r=rows[n];let d=0;for(let i=0;i<r.length;i+=2)d+=L[bq[r[i]]]*r[i+1];dot[n]=d}
    for(let pass=0;pass<5;pass++){let imp=0;for(let k=0;k<nk;k++)for(let ni=0;ni<L.length;ni++){if(ni==bq[k])continue;const dw=L[ni]-L[bq[k]];if(delta(k,dw)<-1e-9){apply(k,dw);bq[k]=ni;imp=1}}if(!imp)break}
    const wb=Float64Array.from(bq,i=>L[i]);const cb=cost(D,P,wb);if(cb<best){best=cb;for(let k=0;k<nk;k++)q[k]=bq[k]}}}
  return {q,best};}
function evalT(tmpl,o){const P=parse(tmpl);const D=dump(P);const r=optimize(D,P,o);r.code=Buffer.byteLength(P.tmpl)-4;r.all=r.total+r.code;r.P=P;return r}
module.exports={parse,dump,optimize,cost,evalT,RN,WR,KEY,DEC,W};
if(require.main===module){let t=fs.readFileSync(process.argv[2],'utf8');for(const a of process.argv.slice(3)){const [x,y]=JSON.parse(a);if(!t.includes(x))throw 'missing '+x;t=t.split(x).join(y)}
  const r=evalT(t);console.log('cont',r.cont.toFixed(1),'quant',r.data.toFixed(1),'nk',r.nk,'side',r.side.toFixed(1),'code',r.code,'TOTAL',r.all.toFixed(1))}
