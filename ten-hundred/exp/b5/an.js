const {parse,dump,optimize,cost}=require('../../build/sb.js');const fs=require('fs');
const P=parse(fs.readFileSync(process.argv[2],'utf8'));const D=dump(P);const r=optimize(D,P,{full:1,passes:8,iters:400});
const L=[...Array(P.nl)].map((_,i)=>P.lev(i));const w=D.keys.map(k=>L[r.levels[k]]);
// type per row: first key's K[0]
const agg={};D.rows.forEach((row,n)=>{let dot=0;for(let i=0;i<row.length;i+=2)dot+=w[row[i]]*row[i+1];const c=(P.bits[n]?Math.log1p(Math.exp(-dot)):Math.log1p(Math.exp(dot)))/Math.LN2/8;
 const ty=D.keys[row[0]].split(',')[0]||'M';(agg[ty]=agg[ty]||[0,0,0])[0]++;agg[ty][1]+=c;agg[ty][2]+=P.bits[n]});
console.log(r.total.toFixed(1),JSON.stringify(agg,(k,v)=>typeof v=='number'?+v.toFixed(1):v));
