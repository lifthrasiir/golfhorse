// front-coding token stream, binary tree symbol coding
const fs=require('fs');
const W=fs.readFileSync(__dirname+'/../ten-hundred.txt','utf8').split('\n').filter(x=>x);
const st=p=>Math.log(p/(1-p)),sq=x=>1/(1+Math.exp(-x));
// tokens: letters 'a'..'z' -> 0..25 ; END with next keep k -> 32+k
function tokens(words){
  const T=[];let prev='';
  // first word: keep 0 implicit
  for(let i=0;i<words.length;i++){
    const w=words[i];
    for(let j=0;j<w.length;j++)T.push({sym:w.charCodeAt(j)-97,path:w.slice(0,j),prevw:prev,first:false});
    const nx=words[i+1];let k=0;if(nx)while(k<w.length&&w[k]===nx[k])k++;
    T.push({sym:32+k,path:w,prevw:prev,end:true});
    prev=w;
  }
  return T;
}
function run(T,ctxfs,{bits:nb=6,lim=255,d=1.5,lr=0.01,p0=0.5,w0=0.3,mctx=()=>0,code=s=>s}={}){
  const ms=ctxfs.map(()=>new Map());const MW=new Map();let bits=0;
  for(const t of T){
    const c=code(t.sym);let node=1;
    const cs=ctxfs.map(f=>f(t));
    for(let b=nb-1;b>=0;b--){
      const bit=c>>b&1;
      const ss=cs.map((c,i)=>{const key=c+'|'+node;let s=ms[i].get(key);if(!s){s={p:p0,n:0};ms[i].set(key,s)}return s});
      let p;
      if(ss.length==1)p=ss[0].p;else{
      const x=ss.map(s=>st(Math.min(Math.max(s.p,1e-4),1-1e-4)));
      const mk=mctx(t)+'|'+node;let w=MW.get(mk);if(!w){w=x.map(()=>w0);MW.set(mk,w)}
      let dot=0;for(let i=0;i<x.length;i++)dot+=w[i]*x[i];
      p=sq(dot);const err=bit-p;for(let i=0;i<x.length;i++)w[i]+=lr*err*x[i];}
      p=Math.min(Math.max(p,1e-5),1-1e-5);
      bits-=Math.log2(bit?p:1-p);
      for(const s of ss){s.n<lim&&s.n++;s.p+=(bit-s.p)/(s.n+d)}
      node=node*2+bit;
    }
  }
  return bits/8;
}
module.exports={W,tokens,run};
if(require.main===module){
const T=tokens(W);
const L=t=>t.path.slice(-1),L2=t=>t.path.slice(-2);
for(const d of [0.6,1.5,3])console.log('o1',d,run(T,[L],{d}).toFixed(0));
for(const lr of [0.003,0.01,0.03])console.log('o0,o1,o2',lr,run(T,[t=>'',L,L2],{lr}).toFixed(0),run(T,[t=>'',L,L2,t=>L(t)+t.path.length],{lr}).toFixed(0));
}
