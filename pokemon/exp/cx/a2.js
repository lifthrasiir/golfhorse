const fs=require('fs');const {S,A,f}=require('./sc.js');
const base=fs.readFileSync('arr.tmpl.js','utf8');let best=[];
for(let d=2;d<=9;d++)for(let a=1;a<=9;a++)for(let b=1;b<=9;b++){
 const t=A(base,[["[1,1]",`[${a},${b}]`],["+=4",`+=${d}`]]);const r=S(t);best.push([r.t,a,b,d,r.d]);}
best.sort((x,y)=>x[0]-y[0]);console.log(best.slice(0,15).map(x=>x.map(v=>+v.toFixed(1)).join(' ')).join('\n'));
