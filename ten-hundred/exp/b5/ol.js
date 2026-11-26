const {parse,dump,optimize,cost}=require('../../build/sb.js');const fs=require('fs');
const P=parse(fs.readFileSync(process.argv[2],'utf8'));const D=dump(P);const r=optimize(D,P,{full:1,passes:8,iters:400});
const L=[...Array(P.nl)].map((_,i)=>P.lev(i));const w0=D.keys.map(k=>L[r.levels[k]]);
console.log('static',cost(D,P,w0).toFixed(1));
for(const lr of [.001,.002,.005,.01,.02]){const w=w0.slice();let tot=0;
 D.rows.forEach((row,n)=>{let dot=0;for(let i=0;i<row.length;i+=2)dot+=w[row[i]]*row[i+1];const p=1/(1+Math.exp(-dot)),b=P.bits[n];tot-=Math.log2(b?p:1-p);
  for(let i=0;i<row.length;i+=2)w[row[i]]+=lr*(b-p)*row[i+1]});console.log(lr,(tot/7).toFixed(1))}
