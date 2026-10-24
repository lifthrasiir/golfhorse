const {ev}=require('./trie.js');
const st=p=>Math.log(p/(1-p)),sq=x=>1/(1+Math.exp(-x));
function run(ctxfs,{lim=255,d=1.5,lr=0.02,mctx=e=>0,p0=0.1,w0=0.3}={}){
  const ms=ctxfs.map(()=>new Map());const W=new Map();let bits=0;
  for(const e of ev){
    const ss=ctxfs.map((f,i)=>{const c=f(e);let s=ms[i].get(c);if(!s){s={p:p0,n:0};ms[i].set(c,s)}return s});
    const x=ss.map(s=>st(Math.min(Math.max(s.p,1e-4),1-1e-4)));
    const mc=mctx(e);let w=W.get(mc);if(!w){w=x.map(()=>w0);W.set(mc,w)}
    let dot=0;for(let i=0;i<x.length;i++)dot+=w[i]*x[i];
    const p=Math.min(Math.max(sq(dot),1e-5),1-1e-5);
    bits-=Math.log2(e.b?p:1-p);
    const err=e.b-p;for(let i=0;i<x.length;i++)w[i]+=lr*err*x[i];
    for(const s of ss){s.n<lim&&s.n++;s.p+=(e.b-s.p)/(s.n+d)}
  }
  return bits/8;
}
module.exports={run};
if(require.main===module){
const L=p=>p.slice(-1),L2=p=>p.slice(-2),D=p=>Math.min(p.length,3);
const sets={
 'k,l1':[e=>e.k,e=>L(e.path)+e.k],
 'k,l1,l2':[e=>e.k,e=>L(e.path)+e.k,e=>L2(e.path)+e.k],
 'k,l1,l2,dk':[e=>e.k,e=>L(e.path)+e.k,e=>L2(e.path)+e.k,e=>D(e.path)+':'+e.k],
 'k,l1,l2,l1d':[e=>e.k,e=>L(e.path)+e.k,e=>L2(e.path)+e.k,e=>D(e.path)+L(e.path)+':'+e.k],
};
for(const [n,s] of Object.entries(sets))for(const lr of [0.005,0.02,0.05])for(const d of [0.6,1.5])console.log(n,lr,d,run(s,{lr,d}).toFixed(0), run(s,{lr,d,mctx:e=>e.k}).toFixed(0));
}
