// Generic semi-static harness: node exp/or/xp.js tmpl.js [out.js] [fit-ms]. True decisions come from an oracle run of the template (env ORC overrides the oracle expression); prints data/side/code estimates, and with out.js builds and self-checks a real entry.
const fs=require('fs');const B5=require(__dirname+'/../../build/build5.js');const {W}=require(__dirname+'/../../exp/cm.js');
const R141="R<9e6&&(R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141)";
function bal(s,i){let d=0;for(let j=i;j<s.length;j++){if(s[j]=='(')d++;else if(s[j]==')'&&--d==0)return j}throw 'unbal'}
const {SET,PRE}=require(__dirname+'/../../exp/cm.js');
// default oracle for the current template (word end = symbol 0, M key negative); for the 2026-11-29 morning templates (E as D`E`, M key an array) use
// ORC="K.raw?SET.has(s):K.map?[...ORD].slice(l+1).some(c=>PRE.has(s+c)):PRE.has(s+[...ORD][K])"
const ORC=process.env.ORC||"K<0?[...ORD].slice(l+1).some(c=>PRE.has(s+c)):K?PRE.has(s+[...ORD][K]):SET.has(s)";
function getBits(src){const ORD=src.match(/"([^"]{30,})"\[/)[1];let t=src.replace(B5.RN141,'0').replace(B5.RN7,'0').replace(B5.WR,'1').replace(B5.DEC,'(b=REC('+ORC+'))');
  const bits=[],out=[];new Function('REC','SET','PRE','ORD','console',t)(b=>(bits.push(+!!b),!!b),SET,PRE,ORD,{log:s=>{out.push(s)}});
  if(out.length!==W.length||new Set(out).size!==W.length||!out.every(w=>SET.has(w)))throw 'oracle output mismatch '+out.length;return bits}
function myparse(src){let P;try{P=B5.parse(src)}catch(e){P={tmpl:src,B:B5.RN141.test(src)?141:128,R0:/R=i=3/.test(src)?3:1}};P.RN=P.B==141?B5.RN141:B5.RN7;P.bits=getBits(src);return P}
function build(src,levels){const P=myparse(src),T=B5.trace(P,levels);let best=null;
  for(const th of ['9e6','8e6','7e6','6e6','5e6','4e6','3e6','2e6','1e7']){const p=B5.encode(P,T,+th);if(!p||p.includes('*/')||p.endsWith('*'))continue;const n=Buffer.byteLength(p);if(!best||n<best.n)best={n,th,payload:p}}
  if(!best)throw 'no encoding';
  const golf=t=>t.replace(/\|\|\(R>>=(\d),m=X\/R\|0,X%=R,([^()]*)m([^()]*)\)/,(_,n,a,b)=>'||'+a+'(X-(X%=R>>='+n+'))/R'+b).replace('h=(h/141|0)||','h=h/141|0||');
  const prog=golf(P.tmpl).replace(/R<\de\d/,'R<'+best.th).replace('DATA',()=>best.payload);
  const got=[];new Function('console',prog)({log:s=>{got.push(s)}});
  if(got.length!==W.length||new Set(got).size!==W.length||!got.every(w=>SET.has(w)))throw 'SELF-CHECK FAILED '+got.length;
  const total=Buffer.byteLength(prog);return {prog,total,payload:best.n,code:total-best.n,th:best.th}}
function dump(src){
  const P=myparse(src);let t=P.tmpl;
  // find t*=A**(F[m=KEY]=F[m]||WR)
  const a=t.indexOf('t*=')+3;let ae;if(t[a]=='('){ae=bal(t,a)+1}else throw 'A must be parenthesised';
  const A=t.slice(a,ae);if(t.slice(ae,ae+2)!='**')throw 'no **';const be=bal(t,ae+2)+1;const B=t.slice(ae+3,be-1);
  const km=B.match(/^F\[m=(.*?)\]=F\[m\]\|\|(\(R>>=(\d),m=X\/R\|0,X%=R,([^()]*)\))$/);if(!km)throw 'bad weight expr '+B;
  const wb=+km[3],lev=new Function('m','j','K','L','return '+km[4]);
  t=t.slice(0,a)+'LOG('+A+','+km[1]+')'+t.slice(be);
  t=t.replace(P.RN,'0').replace(B5.DEC,'(b=!!T[I++],END())');
  const rows=[],kid=new Map(),keys=[];let cur=[];
  const LOG=(r,m)=>{m=m+'';let id=kid.get(m);if(id===undefined){kid.set(m,id=keys.length);keys.push(m)}cur.push(id,-Math.log(r));return 1};
  const out=[];new Function('T','LOG','END','console','var I=0;'+t)(P.bits,LOG,()=>{const mm=new Map();for(let i=0;i<cur.length;i+=2)mm.set(cur[i],(mm.get(cur[i])||0)+cur[i+1]);rows.push([...mm].flat());cur=[]},{log:s=>{out.push(s)}});
  if(out.length!==W.length||new Set(out).size!==W.length)throw 'dump mismatch '+out.length;
  const LVK=keys.map(k=>{const a=k.split(','),j=+a[a.length-1];return [...Array(1<<wb)].map((_,i)=>lev(i,j,a[0]))});for(const a of LVK)for(const v of a)if(!v)throw 'zero level';return {rows,keys,bits:P.bits,wb,LVK};
}
function fit(D,o={}){
  const {rows,keys,bits,LVK}=D,nk=keys.length,N=rows.length,NL=LVK[0].length;
  const idx=[...Array(nk)].map(_=>[]);rows.forEach((r,n)=>{for(let i=0;i<r.length;i+=2)idx[r[i]].push(n,r[i+1])});
  const sg=Float64Array.from(bits,b=>b?-1:1);let seed=o.seed||1;const rnd=()=>(seed=seed*16807%2147483647)/2147483647;
  const q=new Int32Array(nk),dot=new Float64Array(N),cn=new Float64Array(N);const f=x=>x>30?x:Math.log1p(Math.exp(x));
  const reset=()=>{rows.forEach((r,n)=>{let d=0;for(let i=0;i<r.length;i+=2)d+=LVK[r[i]][q[r[i]]]*r[i+1];dot[n]=d;cn[n]=f(sg[n]*d)})};
  const tot=()=>{let s=0;for(let n=0;n<N;n++)s+=cn[n];return s};
  const setk=(k,l)=>{const d=LVK[k][l]-LVK[k][q[k]],ix=idx[k];for(let i=0;i<ix.length;i+=2){const n=ix[i];dot[n]+=d*ix[i+1];cn[n]=f(sg[n]*dot[n])}q[k]=l};
  const gain=(k,l)=>{const d=LVK[k][l]-LVK[k][q[k]],ix=idx[k];let g=0;for(let i=0;i<ix.length;i+=2){const n=ix[i];g+=f(sg[n]*(dot[n]+d*ix[i+1]))-cn[n]}return g};
  const descend=fz=>{for(let imp=1;imp;fz=-1){imp=0;for(let k=0;k<nk;k++)if(k!=fz){let bl=q[k],bg=-1e-9;for(let l=0;l<NL;l++)if(l!=q[k]){const g=gain(k,l);if(g<bg){bg=g;bl=l}}if(bl!=q[k]){setk(k,bl);imp=1}}}return tot()};
  for(let k=0;k<nk;k++){let b0=0;const LV=LVK[k];for(let i=1;i<NL;i++)if(Math.abs(LV[i]-.2)<Math.abs(LV[b0]-.2))b0=i;q[k]=b0}
  reset();let best=descend(),bq=Int32Array.from(q);const t0=Date.now(),ms=o.ms??3000;
  const back=()=>{for(let k=0;k<nk;k++)if(q[k]!=bq[k])setk(k,bq[k])};
  for(let imp=1;imp&&Date.now()-t0<ms;){imp=0;for(let k=0;k<nk;k++)for(let l=0;l<NL;l++)if(l!=bq[k]){setk(k,l);const c=descend(k);if(c<best-1e-9){best=c;bq.set(q);imp=1}else back()}}
  for(;Date.now()-t0<ms;){const np=2+(rnd()*3|0);for(let i=0;i<np;i++)setk(rnd()*nk|0,rnd()*NL|0);const c=descend();if(c<best-1e-9){best=c;bq.set(q)}else back()}
  const levels={};keys.forEach((k,i)=>levels[k]=bq[i]);
  return {levels,data:best/Math.log(141.56),side:nk*D.wb/Math.log2(141.56),nk};
}
module.exports={dump,fit,build,getBits};
if(require.main===module){const src=fs.readFileSync(process.argv[2],'utf8').replace(/\n$/,'');
  const D=dump(src);const r=fit(D,{ms:+(process.argv[4]||3000)});const code=Buffer.byteLength(src)-4-7; // golf() saves 7
  console.log('data',r.data.toFixed(1),'side',r.side.toFixed(1),'sets',r.nk,'code~',code,'est',(r.data+r.side+code).toFixed(1));
  if(process.argv[3]){const b=build(src,m=>r.levels[m+'']);fs.writeFileSync(process.argv[3],b.prog);console.log('REAL',b.total,'payload',b.payload,'code',b.code,'th',b.th)}}
