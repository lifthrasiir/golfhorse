// per-line packed cost (chars) under the decoder-equivalent harness model; sorted by cost
const {run}=require('./cm4.js');const {O,LN}=require('./cm2.js');const fs=require('fs');
const T=fs.readFileSync(process.argv[2],'utf8');
const lc=s=>LN(s).slice(0,2)+'|'+O(1)(s);const P=(s,c)=>[c,'P'+O(1)(s)];
// re-implement with per-char costs
const a=1/6,lr=1/99;const g=new Map(),W=new Map();const cost=new Float64Array(T.length);
for(let i=0;i<T.length;i++){const pre=T.slice(0,i),ch=T.charCodeAt(i);const base=[...[0,1,2,3,4,5].map(j=>O(j)(pre)),lc(pre)];
 for(let c=1,k=6;k>=0;k--){const b=ch>>k&1;const keys=base.map((x,j)=>j+':'+x+'|'+c);
  const ws=P(pre,c).map(m=>{let w=W.get(m);if(!w)W.set(m,w=keys.map(_=>.15));return w});
  let t=1;const q=keys.map((x,j)=>{const n=g.get(x)||[0,0];const r=(n[0]+a)/(n[1]+a);t*=r**(ws[0][j]+ws[1][j]);return Math.log(r)});
  const p=1/(1+t);cost[i]-=Math.log2(b?p:1-p);
  keys.forEach((x,j)=>{for(const w of ws)w[j]-=(b-p)*q[j]*lr;let n=g.get(x);if(!n)g.set(x,n=[0,0]);n[0]*=.9;n[1]*=.9;n[b]++});c=c*2+b}}
let i=0;const rows=[];for(const l of T.split('\n')){let b=0;for(let j=0;j<=l.length;j++)b+=cost[i+j]||0;i+=l.length+1;rows.push([b/7,l])}
const tot=rows.reduce((s,r)=>s+r[0],0);
(process.argv[3]=='sort'?rows.slice().sort((x,y)=>y[0]-x[0]):rows).forEach(r=>console.log(r[0].toFixed(1).padStart(6),r[1].slice(0,120)));
console.error('total',tot.toFixed(1));
