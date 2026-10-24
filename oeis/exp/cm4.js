// cm2 with a pluggable count update: up(n,b) mutates n=[n0,n1] (raw counts; a = prior added to both).
function run(T,opt={}){
  const ctx=opt.ctx,sel=opt.sel||((s,c)=>[c]);
  const a=opt.a??1/4,lr=opt.lr??1/70,w0=opt.w0??.3,up=opt.up;
  const g=new Map(),W=new Map();let bits=0;
  for(let i=0;i<T.length;i++){
    const pre=T.slice(0,i),ch=T.charCodeAt(i);const base=ctx(pre);
    for(let c=1,k=6;k>=0;k--){
      const b=ch>>k&1;const keys=base.map((x,j)=>j+':'+x+'|'+c);
      const ws=sel(pre,c).map(m=>{let w=W.get(m);if(!w)W.set(m,w=keys.map(_=>w0/(opt.nsel||1)));return w});
      let t=1;const q=keys.map((x,j)=>{const n=g.get(x)||[0,0];const r=(n[0]+a)/(n[1]+a);let e=0;for(const w of ws)e+=w[j];t*=r**e;return Math.log(r)});
      const p=1/(1+t);bits-=Math.log2(b?p:1-p);
      keys.forEach((x,j)=>{for(const w of ws)w[j]-=(b-p)*q[j]*lr;let n=g.get(x);if(!n)g.set(x,n=[0,0]);up(n,b)});
      c=c*2+b;
    }
  }
  return {bits,bytes:bits/7};
}
module.exports={run};
