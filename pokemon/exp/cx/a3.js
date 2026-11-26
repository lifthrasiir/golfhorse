const fs=require('fs');const {S,A,f}=require('./sc.js');
const base=fs.readFileSync('arr21.tmpl.js','utf8');let best=[];
const [D0,D1]=process.argv.slice(2).map(Number);
for(let d=D0;d<=D1;d++)for(let a=1;a<=9;a++)for(let b=1;b<=9;b++){
 const t=A(base,[["[2,1]",`[${a},${b}]`],["+=5",`+=${d}+b`]]);const r=S(t);best.push([r.t,a,b,d,r.d]);}
best.sort((x,y)=>x[0]-y[0]);console.log(best.slice(0,8).map(x=>x.map(v=>+v.toFixed(1)).join(' ')).join('\n'));
