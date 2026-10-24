// Parametric text CM harness: 7-bit symbols, MSB first, count-based inputs, product-form logistic mixing.
// run(text,opt) -> {bytes} where bytes is the ideal code length / 7 (7 bits per payload char).
function run(T,opt={}){
  const ctx=opt.ctx||((s,i)=>[0,1,2,3,4,5].map(j=>j+s.slice(Math.max(0,i-j),i)));
  const sel=opt.sel||((s,i,c)=>c);
  const a=opt.a??1/3,lr=opt.lr??1/70,w0=opt.w0??.3,lim=opt.lim??1e9;
  const g=new Map(),W=new Map();let bits=0;
  for(let i=0;i<T.length;i++){
    const ch=T.charCodeAt(i);if(ch>127)throw 'non-ascii';
    const base=ctx(T,i);
    for(let c=1,k=6;k>=0;k--){
      const b=ch>>k&1;
      const keys=base.map(x=>x+'|'+c);
      const m=sel(T,i,c);let w=W.get(m);if(!w)W.set(m,w=keys.map(_=>w0));
      let t=1;const q=keys.map((x,j)=>{const n=g.get(x)||[0,0];const r=(n[0]+a)/(n[1]+a);t*=r**w[j];return Math.log(r)});
      let p=1/(1+t);
      bits-=Math.log2(b?p:1-p);
      keys.forEach((x,j)=>{w[j]-=(b-p)*q[j]*lr;let n=g.get(x);if(!n)g.set(x,n=[0,0]);n[b]++;if(n[0]+n[1]>lim){n[0]/=2;n[1]/=2}});
      c=c*2+b;
    }
  }
  return {bits,bytes:bits/7};
}
module.exports={run};
if(require.main===module){const T=require('fs').readFileSync(process.argv[2],'utf8');console.log(run(T).bytes.toFixed(1))}
// per-position cost (bits) variant
function costs(T,opt={}){
  const ctx=opt.ctx||((s,i)=>[0,1,2,3,4,5].map(j=>j+s.slice(Math.max(0,i-j),i)));
  const sel=opt.sel||((s,i,c)=>c);
  const a=opt.a??1/3,lr=opt.lr??1/70,w0=opt.w0??.3,lim=opt.lim??1e9;
  const g=new Map(),W=new Map();const out=new Float64Array(T.length);
  for(let i=0;i<T.length;i++){
    const ch=T.charCodeAt(i);const base=ctx(T,i);
    for(let c=1,k=6;k>=0;k--){
      const b=ch>>k&1;const keys=base.map(x=>x+'|'+c);
      const m=sel(T,i,c);let w=W.get(m);if(!w)W.set(m,w=keys.map(_=>w0));
      let t=1;const q=keys.map((x,j)=>{const n=g.get(x)||[0,0];const r=(n[0]+a)/(n[1]+a);t*=r**w[j];return Math.log(r)});
      let p=1/(1+t);out[i]-=Math.log2(b?p:1-p);
      keys.forEach((x,j)=>{w[j]-=(b-p)*q[j]*lr;let n=g.get(x);if(!n)g.set(x,n=[0,0]);n[b]++;if(n[0]+n[1]>lim){n[0]/=2;n[1]/=2}});
      c=c*2+b;
    }
  }
  return out;
}
module.exports.costs=costs;
