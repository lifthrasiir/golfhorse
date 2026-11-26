const {parse,dump,optimize,cost}=require('../../build/sb.js');const fs=require('fs');
const P=parse(fs.readFileSync(process.argv[2],'utf8'));const D=dump(P);const r=optimize(D,P,{full:1,passes:8,iters:400});
const L=[...Array(P.nl)].map((_,i)=>P.lev(i));const w=D.keys.map(k=>L[r.levels[k]]);const bits=P.bits;
const ty=D.rows.map(row=>D.keys[row[0]].split(',')[0]);
const dots=D.rows.map(row=>{let d=0;for(let i=0;i<row.length;i+=2)d+=w[row[i]]*row[i+1];return d});
const H=(p,b)=>-Math.log2(b?p:1-p);let base=0;dots.forEach((d,n)=>base+=H(1/(1+Math.exp(-d)),bits[n]));console.log('base',(base/7).toFixed(1));
// SSE: key (type, bucket=round(dot*k)); cell [a0,a1] prior from ... ; combine modes
function run(k,p0,p1,inc,mode,w2,typed=1){const T=new Map();let tot=0;
 dots.forEach((d,n)=>{const key=(typed?ty[n]:'')+'|'+Math.round(d*k);let z=T.get(key);if(!z)T.set(key,z=[p0,p1]);
  const ps=z[1]/(z[0]+z[1]),p=1/(1+Math.exp(-d));let f;
  if(mode=='rep')f=ps;else if(mode=='avg')f=(p+ps*w2)/(1+w2);else f=1/(1+Math.exp(-d-w2*Math.log(z[1]/z[0])));
  f=Math.min(Math.max(f,1e-6),1-1e-6);tot+=H(f,bits[n]);z[bits[n]]+=inc});return tot/7}
let best=[1e9];
for(const k of [.5,1,2,3])for(const [p0,p1] of [[1,1],[2,2],[.5,.5]])for(const inc of [1,2])for(const [mode,ws] of [['rep',[0]],['avg',[.5,1,2]],['prod',[.1,.2,.3,.5]]])for(const w2 of ws)for(const typed of [0,1]){
 const c=run(k,p0,p1,inc,mode,w2,typed);if(c<best[0])best=[c,k,p0,p1,inc,mode,w2,typed]}
console.log('best',best.map(x=>typeof x=='number'?+x.toFixed?.(2)||x:x).join(' '));
// prior from bucket center (interp-free): p0/p1 set so initial ps = sigmoid(bucket)
function run2(k,n0,inc,w2){const T=new Map();let tot=0;dots.forEach((d,n)=>{const bk=Math.round(d*k),key=ty[n]+'|'+bk;let z=T.get(key);if(!z){const q=1/(1+Math.exp(-bk/k));T.set(key,z=[n0*(1-q),n0*q])}
 const ps=z[1]/(z[0]+z[1]),p=1/(1+Math.exp(-d));const f=Math.min(Math.max((p+ps*w2)/(1+w2),1e-6),1-1e-6);tot+=H(f,bits[n]);z[bits[n]]+=inc});return tot/7}
let b2=[1e9];for(const k of [.5,1,2,3,4])for(const n0 of [1,2,4,8,16])for(const inc of [1])for(const w2 of [.5,1,2,4,1e9]){const c=run2(k,n0,inc,w2);if(c<b2[0])b2=[c,k,n0,w2]}
console.log('best prior-centered',b2.join(' '));
