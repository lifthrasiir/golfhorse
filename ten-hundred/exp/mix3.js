const {ev}=require('./trie2.js');
const st=p=>Math.log(p/(1-p)),sq=x=>1/(1+Math.exp(-x));
// ctxfs return key or null(not used)
function run(ctxfs,{lim=255,d=0.6,lr=0.004,p0=0.5,w0=0.3,mctx=e=>e.t,brk=false}={}){
  const ms=ctxfs.map(()=>new Map());const MW=new Map();let bits=0;const acc={};
  for(const e of ev){
    const ss=ctxfs.map((f,i)=>{const c=e.t+f(e);let s=ms[i].get(c);if(!s){s={p:p0,n:0};ms[i].set(c,s)}return s});
    const x=ss.map(s=>st(Math.min(Math.max(s.p,1e-4),1-1e-4)));
    const mc=mctx(e);let w=MW.get(mc);if(!w){w=x.map(()=>w0);MW.set(mc,w)}
    let dot=0;for(let i=0;i<x.length;i++)dot+=w[i]*x[i];
    const p=Math.min(Math.max(sq(dot),1e-5),1-1e-5);
    const c=-Math.log2(e.b?p:1-p);bits+=c;acc[e.t]=(acc[e.t]||0)+c/8;
    const err=e.b-p;for(let i=0;i<x.length;i++)w[i]+=lr*err*x[i];
    for(const s of ss){s.n<lim&&s.n++;s.p+=(e.b-s.p)/(s.n+d)}
  }
  if(brk)console.log(acc);
  return bits/8;
}
module.exports={run,ev};
if(require.main===module){
const L=p=>p.slice(-1),L2=p=>p.slice(-2),L3=p=>p.slice(-3),D=p=>Math.min(p.length,3);
const K=e=>e.t=='L'?e.k:e.t=='M'?Math.min(e.nc,3)+':'+e.endk:'';
const sets={
 a:[e=>K(e),e=>L(e.path)+K(e),e=>L2(e.path)+K(e),e=>D(e.path)+':'+K(e)],
 b:[e=>K(e),e=>L(e.path)+K(e),e=>L2(e.path)+K(e),e=>D(e.path)+':'+K(e),e=>e.t=='L'?e.k+':'+e.last:K(e)],
 c:[e=>K(e),e=>L(e.path)+K(e),e=>L2(e.path)+K(e),e=>D(e.path)+':'+K(e),e=>e.t=='L'?e.k+':'+e.nc+e.end:K(e)],
 d:[e=>K(e),e=>L(e.path)+K(e),e=>L2(e.path)+K(e),e=>L3(e.path)+K(e),e=>D(e.path)+':'+K(e),e=>e.t=='L'?e.k+':'+e.nc+e.end:K(e)],
};
for(const [n,s] of Object.entries(sets))for(const lr of [0.002,0.004,0.008])console.log(n,lr,run(s,{lr}).toFixed(0),run(s,{lr,mctx:e=>e.t+(e.t=='L'?e.k:'')}).toFixed(0));
run(sets.c,{brk:true});
}
