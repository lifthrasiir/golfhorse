// multi-symbol child coding sim: symbol in {letters after prev} ∪ {END}; geometric mix of context counts
const {W,SET,PRE}=require('../bits2.js');
const ORD=[...(process.argv[2]||'oeiuaydrlnhgtswpcmkfbvxzjq')];const A=26,END=26;
const ORDS=[1,2,3,5];
// collect events: {s,u,prev,first(non-word first child => no END),x}
const ev=[];(function G(s,u){let prev=-1;const w=SET.has(s);
  for(;;){const cand=[];for(let c=prev+1;c<A;c++)cand.push(c);let x=END;for(const c of cand)if(PRE.has(s+ORD[c])){x=c;break}
    const allowEnd=!(prev<0&&!w);ev.push({s,u,prev,allowEnd,x});if(x==END)break;G(s+ORD[x],u+(x<6?1:0));prev=x}})('','3');
console.log('events',ev.length);
// feature sets: for each event, for each input k (8 inputs), the context key; weight key per input
function sim(o){const nI=8;const C=new Map();// ctx key -> Float64Array(27)
  // first pass: compute per-event per-input count vectors (online), store log(c+a) for candidates
  const data=[];
  for(const e of ev){const cands=[];for(let c=e.prev+1;c<A;c++)cands.push(c);if(e.allowEnd)cands.push(END);
    const ins=[];let k=0;for(const j of ORDS)for(const [vi,v] of [[0,e.s],[1,e.u]]){const key=j+'|'+vi+'|'+v.slice(-j)+(o.prevCtx?'|'+(e.prev<0):'');let c=C.get(key);if(!c)C.set(key,c=new Float64Array(27));
      const wk=o.wkey(j,vi,e);ins.push([wk,cands.map(y=>Math.log(c[y]+(y==END?o.aE:o.a)))]);}
    data.push({cands,ins,xi:cands.indexOf(e.x)});
    for(const j of ORDS)for(const [vi,v] of [[0,e.s],[1,e.u]]){const key=j+'|'+vi+'|'+v.slice(-j)+(o.prevCtx?'|'+(e.prev<0):'');C.get(key)[e.x]+=1}}
  // weight keys
  const wid=new Map();for(const d of data)for(const inp of d.ins){if(!wid.has(inp[0]))wid.set(inp[0],wid.size);inp[0]=wid.get(inp[0])}
  const nk=wid.size,w=new Float64Array(nk).fill(.3),m=new Float64Array(nk),v=new Float64Array(nk);
  const loss=(w,g)=>{let tot=0;for(const d of data){const n=d.cands.length;const sc=new Float64Array(n);for(const [k,f] of d.ins)for(let i=0;i<n;i++)sc[i]+=w[k]*f[i];
     let mx=-1e9;for(let i=0;i<n;i++)mx=Math.max(mx,sc[i]);let Z=0;const p=new Float64Array(n);for(let i=0;i<n;i++){p[i]=Math.exp(sc[i]-mx);Z+=p[i]}
     tot-=Math.log2(p[d.xi]/Z);if(g)for(const [k,f] of d.ins){let ef=0;for(let i=0;i<n;i++)ef+=p[i]/Z*f[i];g[k]+=ef-f[d.xi]}}return tot/7};
  for(let it=1;it<=(o.iters||300);it++){const g=new Float64Array(nk);loss(w,g);for(let k=0;k<nk;k++){m[k]=.9*m[k]+.1*g[k];v[k]=.999*v[k]+.001*g[k]*g[k];w[k]-=.02*(m[k]/(1-.9**it))/(Math.sqrt(v[k]/(1-.999**it))+1e-8)}}
  return {cost:loss(w),nk,w:[...w].map(x=>+x.toFixed(2))}}
const wkA=(j,vi,e)=>[j,vi,!e.s[j]]+'';

console.log('--- wider');
for(const a of [.02,.05])for(const aE of [1,2,4]){const r=sim({a,aE,wkey:wkA,iters:200});console.log('a',a,'aE',aE,r.cost.toFixed(1))}
