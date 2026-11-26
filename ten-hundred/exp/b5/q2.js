// pairwise refinement of quantised levels after sb.optimize
const {parse,dump,optimize,cost}=require('../../build/sb.js');const fs=require('fs');
const P=parse(fs.readFileSync(process.argv[2],'utf8'));const D=dump(P);const r=optimize(D,P,{full:1,passes:8,iters:400});
const L=[...Array(P.nl)].map((_,i)=>P.lev(i));const q=D.keys.map(k=>r.levels[k]);const w=Float64Array.from(q,i=>L[i]);
let best=cost(D,P,w);console.log('start',best.toFixed(2));const nk=q.length;
for(let pass=0;pass<3;pass++){let imp=0;
 for(let a=0;a<nk;a++)for(let b=a+1;b<nk;b++)for(const da of [-1,1])for(const db of [-1,1]){const x=q[a]+da,y=q[b]+db;if(x<0||y<0||x>=L.length||y>=L.length)continue;
  w[a]=L[x];w[b]=L[y];const c=cost(D,P,w);if(c<best-1e-9){best=c;q[a]=x;q[b]=y;imp=1}else{w[a]=L[q[a]];w[b]=L[q[b]]}}
 console.log('pass',pass,best.toFixed(2));if(!imp)break}
