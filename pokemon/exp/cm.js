// Experiment harness: trie DFS (E/M/L decisions) + logistic mixing of hashed counters.
// Usage: require('./cm.js').run(opt) -> {bits}
const fs=require('fs');
const W=fs.readFileSync(__dirname+'/../pokemon.txt','utf8').split('\n').filter(x=>x);
const SET=new Set(W);const PRE=new Set();for(const w of W)for(let i=0;i<=w.length;i++)PRE.add(w.slice(0,i));
const SPEC=[...new Set([...W.join('')].filter(c=>!/[a-z]/.test(c)))].join('');
function run(opt={}){
  const ORD=[...(opt.ord||'aeoiruylntsmcdpghbkwfvzxqj')+(opt.spec??SPEC)];
  const A=ORD.length;
  const lr=opt.lr??0.02,d=opt.d??1.5,lim=opt.lim??255,w0=opt.w0??0.3;
  const ctx=opt.ctx;const mix=opt.mix||(K=>K[0]);
  const P=new Map(),N=new Map(),Wt={};let bits=0;const acc={};let V='';const out=[];
  function B(K,s,truth){
    const keys=ctx(s,K,{V});const m=mix(K,s);
    const w=Wt[m]||(Wt[m]=keys.map(_=>w0));
    let dot=opt.bias??0;const x=keys.map((k,i)=>{const p=P.get(k)??.5;const v=Math.log(p/(1-p));dot+=w[i]*v;return v});
    let p=1/(1+Math.exp(-dot));p=Math.min(Math.max(p,1/8192),1-1/8192);
    const b=+truth;const cb=-Math.log2(b?p:1-p);bits+=cb;acc[K[0]]=(acc[K[0]]||0)+cb/8;
    const e=b-p;keys.forEach((k,i)=>{w[i]+=lr*e*x[i];const n=Math.min((N.get(k)||0)+1,lim);N.set(k,n);const q=P.get(k)??.5;P.set(k,Math.min(Math.max(q+(b-q)/(n+d),1e-4),1-1e-4))});
    return b;
  }
  function G(s){
    let nc=0,last=-1;
    const has=c=>PRE.has(s+ORD[c]);
    const more=()=>{for(let c=last+1;c<A;c++)if(has(c))return 1;return 0};
    const e=s&&B('E',s,SET.has(s));if(e)out.push(V=s);
    for(;(!e&&!nc&&s)||B('M'+e+!nc,s,more());nc++){
      let c=last+1;for(;c<A-1&&!B('L'+ORD[c],s,has(c));c++);
      G(s+ORD[c]);last=c;
    }
  }
  G('');
  if(out.length!==W.length)throw 'bad '+out.length;
  return {bits,bytes:bits/7,acc};
}
module.exports={W,SET,PRE,SPEC,run};
