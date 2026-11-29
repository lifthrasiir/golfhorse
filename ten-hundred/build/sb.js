// semi-static weights pipeline: dump -> optimize levels -> trace -> encode
const fs=require('fs');const {bits:mk,W}=require('../exp/bits2.js');
const RN=/R<(\de\d)&&\((?:R<<=7,X=X<<7\|\(F\+0\)\.charCodeAt\(i\+\+\)|R\*=141,h=\(h\/141\|0\)\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+14,X=X\*141\+--h%141)\)/;
const WR=/\(R>>=(\d),m=X\/R\|0,X%=R,([^()]*)\)/;           // weight read; group2 = level expr in m
const KEY=/F\[m=(.*?)\]=F\[m\]\|\|/;
const DEC=/R=\(b=X<\(y=R\/\+\+t\|0\)\)\?y:\(X-=y,R-y\)/;
const bcache={};
const {SET,PRE}=require('../exp/bits2.js');
// default oracle for the current template: L key ++l starting at -1 (K=0 is the word-end/E decision, K>0 the letter ORD[K-1]), M key negative.
// Older templates: E as a tagged template and 1-based L: ORC="K.raw?SET.has(s):K>0?PRE.has(s+ORD[K-1]):[...ORD].slice(l).some(c=>PRE.has(s+c))";
// 0-based L with key ++l+.5: ORC="K.raw?SET.has(s):K%1?PRE.has(s+ORD[K-.5]):[...ORD].slice(l+1).some(c=>PRE.has(s+c))"
const ORC=process.env.ORC||"K>0?PRE.has(s+ORD[K-1]):K?[...ORD].slice(l).some(c=>PRE.has(s+c)):SET.has(s)";
function orc(tmpl,ORD){const t=tmpl.replace(RN,'0').replace(WR,'(1)').replace(DEC,'(b=REC('+ORC+'))');const bits=[],out=[];
  new Function('REC','SET','PRE','ORD','console',t)(b=>(bits.push(+!!b),!!b),SET,PRE,ORD,{log:s=>{out.push(s)}});
  if(out.length!==W.length||new Set(out).size!==W.length||!out.every(w=>SET.has(w)))throw 'oracle output mismatch '+out.length;return bits}
function parse(tmpl){tmpl=tmpl.replace(/\n$/,'');
  const ORD=tmpl.match(/(["'])[_a-z]?([a-z]{26})\1/)[2];
  const o={forceM:!/l<0>[eb]|-l>b|!l>b|!~l/.test(tmpl),lastAsk:true,rev:false,invL:/for\(;D\(/.test(tmpl)};const bits=process.env.NOORC?(bcache[ORD+JSON.stringify(o)]||(bcache[ORD+JSON.stringify(o)]=mk(ORD,o))):(bcache[tmpl]||(bcache[tmpl]=orc(tmpl,ORD)));
  const wb=+tmpl.match(WR)[1],lev=new Function('m','return '+tmpl.match(WR)[2]);
  for(let i=0;i<1<<wb;i++)if(!lev(i))throw 'zero level';const t0=+(tmpl.match(/[\[,]t=([\d.]+)[,\]]/)||[0,1])[1];return {tmpl,bits,wb,lev,nl:1<<wb,bias:-Math.log(t0)};}
// dump: per decision rows of (key, st)
function bal(s,i){let d=0;for(let j=i;j<s.length;j++){if(s[j]=='(')d++;else if(s[j]==')'&&--d==0)return j}throw 'unbal'}
function dump(P){
  const keyExpr=P.tmpl.match(KEY)[1];
  let t=P.tmpl;{const a=t.indexOf('t*=')+3;if(t[a]!='(')throw 'A must be parenthesised';const ae=bal(t,a)+1;if(t.slice(ae,ae+2)!='**')throw 'no **';const be=bal(t,ae+2)+1;
    t=t.slice(0,a)+'LOG('+t.slice(a,ae)+','+keyExpr+',I)'+t.slice(be)}
  t=t.replace(RN,'0').replace(DEC,'(b=!!T[I++],END())');
  const rows=[],kid=new Map(),keys=[];let cur=[];
  const SCF=process.env.SC?new Function('I','c','return '+process.env.SC):null;const LOG=(A,m,I)=>{m=m+'';let id=kid.get(m);if(id===undefined){kid.set(m,id=keys.length);keys.push(m)}cur.push(id,-Math.log(A)*(SCF?SCF(I,A):1));return 1};
  const out=[];new Function('T','LOG','END','console','var I=0;'+t)(P.bits,LOG,()=>{rows.push(cur);cur=[]},{log:s=>{out.push(s)}});
  if(out.length!==W.length||new Set(out).size!==W.length||!out.every(w=>W.includes(w)))throw 'dump output mismatch';
  return {rows,keys};}
function cost(D,P,w){let tot=0;const {rows}=D,bits=P.bits;for(let n=0;n<rows.length;n++){const r=rows[n];let dot=P.bias;for(let i=0;i<r.length;i+=2)dot+=w[r[i]]*r[i+1];
    tot+=bits[n]?Math.log1p(Math.exp(-dot)):Math.log1p(Math.exp(dot))}return tot/Math.LN2/7}
function optimize(D,P,o={}){
  const nk=D.keys.length,{rows}=D,bits=P.bits;const w=new Float64Array(nk).fill(.2),m=new Float64Array(nk),v=new Float64Array(nk);
  for(let it=1;it<=(o.iters||250);it++){const g=new Float64Array(nk);
    for(let n=0;n<rows.length;n++){const r=rows[n];let dot=P.bias;for(let i=0;i<r.length;i+=2)dot+=w[r[i]]*r[i+1];const d=1/(1+Math.exp(-dot))-bits[n];for(let i=0;i<r.length;i+=2)g[r[i]]+=d*r[i+1]}
    for(let k=0;k<nk;k++){m[k]=.9*m[k]+.1*g[k];v[k]=.999*v[k]+.001*g[k]*g[k];w[k]-=.01*(m[k]/(1-.9**it))/(Math.sqrt(v[k]/(1-.999**it))+1e-8)}}
  const cont=cost(D,P,w);
  // quantize + coordinate descent over levels
  const L=[...Array(P.nl)].map((_,i)=>P.lev(i));const q=Array.from(w,x=>{let b=0;for(let i=1;i<L.length;i++)if(Math.abs(L[i]-x)<Math.abs(L[b]-x))b=i;return b});
  const wq=Float64Array.from(q,i=>L[i]);let best=cost(D,P,wq);
  for(let pass=0;pass<(o.passes??3);pass++){let imp=0;for(let k=0;k<nk;k++){for(const d of (o.full?[-3,-2,-1,1,2,3]:[-1,1])){const ni=q[k]+d;if(ni<0||ni>=L.length)continue;wq[k]=L[ni];const c=cost(D,P,wq);if(c<best-1e-9){best=c;q[k]=ni;imp=1}else wq[k]=L[q[k]]}}if(!imp)break}
  if(o.pair)for(let pass=0;pass<3;pass++){let imp=0;for(let a=0;a<nk;a++)for(let b=a+1;b<nk;b++)for(const da of [-1,1])for(const db of [-1,1]){const x=q[a]+da,y=q[b]+db;if(x<0||y<0||x>=L.length||y>=L.length)continue;
    wq[a]=L[x];wq[b]=L[y];const c=cost(D,P,wq);if(c<best-1e-9){best=c;q[a]=x;q[b]=y;imp=1}else{wq[a]=L[q[a]];wq[b]=L[q[b]]}}if(!imp)break}
  const lv={};D.keys.forEach((k,i)=>lv[k]=q[i]);
  return {cont,data:best,side:nk*P.wb/7,total:best+nk*P.wb/7,levels:lv,nk};}
function evalT(tmpl,o){const P=parse(tmpl);const D=dump(P);const r=optimize(D,P,o);r.code=Buffer.byteLength(P.tmpl)-4;r.all=r.total+r.code;r.P=P;return r}
module.exports={parse,dump,optimize,cost,evalT,RN,WR,KEY,DEC,W};
if(require.main===module){let t=fs.readFileSync(process.argv[2],'utf8');for(const a of process.argv.slice(3)){const [x,y]=JSON.parse(a);if(!t.includes(x))throw 'missing '+x;t=t.split(x).join(y)}
  const r=evalT(t);console.log('cont',r.cont.toFixed(1),'quant',r.data.toFixed(1),'nk',r.nk,'side',r.side.toFixed(1),'code',r.code,'TOTAL',r.all.toFixed(1))}
