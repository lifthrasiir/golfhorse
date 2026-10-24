// cm2 + optional APM stage: apm(pre,c)->key; p' = mix of p and interpolated table on stretch(p).
function run(T,opt={}){
  const ctx=opt.ctx,sel=opt.sel||((s,c)=>[c]);
  const a=opt.a??1/4,lr=opt.lr??1/70,w0=opt.w0??.3,lim=opt.lim??30;
  const g=new Map(),W=new Map(),A=new Map();let bits=0;
  const st=p=>Math.log(p/(1-p)),sq=x=>1/(1+Math.exp(-x));
  for(let i=0;i<T.length;i++){
    const pre=T.slice(0,i),ch=T.charCodeAt(i);const base=ctx(pre);
    for(let c=1,k=6;k>=0;k--){
      const b=ch>>k&1;const keys=base.map((x,j)=>j+':'+x+'|'+c);
      const ws=sel(pre,c).map(m=>{let w=W.get(m);if(!w)W.set(m,w=keys.map(_=>w0/(opt.nsel||1)));return w});
      let t=1;const q=keys.map((x,j)=>{const n=g.get(x)||[0,0];const r=(n[0]+a)/(n[1]+a);let e=0;for(const w of ws)e+=w[j];t*=r**e;return Math.log(r)});
      let p=1/(1+t);p=Math.min(Math.max(p,1e-6),1-1e-6);
      let pf=p,upd=null;
      if(opt.apm){
        const key=opt.apm(pre,c);let tb=A.get(key);if(!tb)A.set(key,tb=[...Array(33)].map((_,j)=>sq((j-16)/2)));
        let z=(Math.max(-7.99,Math.min(7.99,st(p)))+8)*2,o=z|0,f=z-o;
        const pa=tb[o]*(1-f)+tb[o+1]*f;pf=p*(1-opt.aw)+pa*opt.aw;
        upd=()=>{tb[o]+=(b-tb[o])*opt.ar*(1-f);tb[o+1]+=(b-tb[o+1])*opt.ar*f};
      }
      bits-=Math.log2(b?pf:1-pf);
      if(upd)upd();
      keys.forEach((x,j)=>{for(const w of ws)w[j]-=(b-p)*q[j]*lr;let n=g.get(x);if(!n)g.set(x,n=[0,0]);n[b]++;if(n[0]+n[1]>lim){n[0]/=2;n[1]/=2}});
      c=c*2+b;
    }
  }
  return {bits,bytes:bits/7};
}
module.exports={run};
