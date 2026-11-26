// Discrete weight-level fit for semi-static templates: exact coordinate descent over the levels with incremental
// cost updates, restarted by iterated local search (perturb a few sets, descend again). The counts do not depend on
// the weights, so the dumped stretches are fixed and the cost is exact up to coder rounding.
// fit(tmpl7,{ms,seed,init}) -> {levels:{key:level},data,side,total (7-bit bytes),nk}
const {parse,dump}=require('../exp/ss/sb.js');
const dcache=new Map();
function fit(tmpl,o={}){
  const P=parse(tmpl);const dk=tmpl.replace(/\(R>>=\d,m=X\/R\|0,X%=R,[^()]*\)/,'');let D=dcache.get(dk);if(!D)dcache.set(dk,D=dump(P));
  const {rows,keys}=D,bits=P.bits,nk=keys.length,N=rows.length,NL=P.nl;const LV=[...Array(NL)].map((_,i)=>P.lev(i));
  const idx=[...Array(nk)].map(_=>[]);rows.forEach((r,n)=>{for(let i=0;i<r.length;i+=2)idx[r[i]].push(n,r[i+1])});
  const sg=Float64Array.from(bits,b=>b?-1:1);            // cost_n = log1p(exp(sg*dot))
  let seed=o.seed||1;const rnd=()=>(seed=seed*16807%2147483647)/2147483647;
  const q=new Int32Array(nk),dot=new Float64Array(N),cn=new Float64Array(N);
  const f=x=>x>30?x:Math.log1p(Math.exp(x));
  const reset=()=>{dot.fill(0);rows.forEach((r,n)=>{let d=0;for(let i=0;i<r.length;i+=2)d+=LV[q[r[i]]]*r[i+1];dot[n]=d;cn[n]=f(sg[n]*d)})};
  const tot=()=>{let s=0;for(let n=0;n<N;n++)s+=cn[n];return s};
  const setk=(k,l)=>{const d=LV[l]-LV[q[k]],ix=idx[k];for(let i=0;i<ix.length;i+=2){const n=ix[i];dot[n]+=d*ix[i+1];cn[n]=f(sg[n]*dot[n])}q[k]=l};
  const gain=(k,l)=>{const d=LV[l]-LV[q[k]],ix=idx[k];let g=0;for(let i=0;i<ix.length;i+=2){const n=ix[i];g+=f(sg[n]*(dot[n]+d*ix[i+1]))-cn[n]}return g};
  const descend=fz=>{for(let imp=1;imp;fz=-1){imp=0;for(let k=0;k<nk;k++)if(k!=fz){let bl=q[k],bg=-1e-9;for(let l=0;l<NL;l++)if(l!=q[k]){const g=gain(k,l);if(g<bg){bg=g;bl=l}}if(bl!=q[k]){setk(k,bl);imp=1}}}return tot()};
  const near=x=>{let b=0;for(let i=1;i<NL;i++)if(Math.abs(LV[i]-x)<Math.abs(LV[b]-x))b=i;return b};
  for(let k=0;k<nk;k++)q[k]=o.init&&o.init[keys[k]]!==undefined?o.init[keys[k]]:near(.2);
  reset();let best=descend(),bq=Int32Array.from(q);const t0=Date.now(),ms=o.ms??1500;
  const back=()=>{for(let k=0;k<nk;k++)if(q[k]!=bq[k])setk(k,bq[k])};
  // kick pass: force one set to another level, hold it for one sweep, descend; repeat until no kick helps
  for(let imp=1;imp&&Date.now()-t0<ms;){imp=0;for(let k=0;k<nk;k++)for(let l=0;l<NL;l++)if(l!=bq[k]){setk(k,l);const c=descend(k);if(c<best-1e-9){best=c;bq.set(q);imp=1}else back()}}
  // then random multi-set perturbations for the remaining time
  for(;Date.now()-t0<ms;){const np=2+(rnd()*3|0);for(let i=0;i<np;i++)setk(rnd()*nk|0,rnd()*NL|0);
    const c=descend();if(c<best-1e-9){best=c;bq.set(q)}else back()}
  const levels={};keys.forEach((k,i)=>levels[k]=bq[i]);const data=best/Math.LN2/7,side=nk*P.wb/7;
  return {levels,data,side,total:data+side,nk,P};
}
module.exports={fit};
if(require.main===module){const t=require('fs').readFileSync(process.argv[2],'utf8').replace(/\n$/,'').replace("R<9e6&&(R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141)","R<9e6&&(R<<=7,X=X<<7|(F+0).charCodeAt(i++))");
  for(const ms of [0,3000,10000,30000]){const t0=Date.now();const r=fit(t,{ms});console.log('ms',ms,'data',r.data.toFixed(2),'side',r.side.toFixed(1),'total7',r.total.toFixed(2),'sets',r.nk,Date.now()-t0,'ms')}}
