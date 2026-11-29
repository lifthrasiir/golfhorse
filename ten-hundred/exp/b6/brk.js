const fs=require('fs');const {parse,dump,optimize}=require('../../build/sb.js');
const P=parse(fs.readFileSync(process.argv[2],'utf8'));const D=dump(P);const r=optimize(D,P,{full:1,passes:4,iters:300});
const w=D.keys.map(k=>P.lev(r.levels[k]));const by={},cnt={};
D.rows.forEach((row,n)=>{let dot=P.bias;for(let i=0;i<row.length;i+=2)dot+=w[row[i]]*row[i+1];const c=(P.bits[n]?Math.log1p(Math.exp(-dot)):Math.log1p(Math.exp(dot)))/Math.LN2/7;
 const t=D.keys[row[0]].split(',')[0];by[t]=(by[t]||0)+c;cnt[t]=(cnt[t]||0)+1});
console.log(by,cnt,r.data);
console.log(D.keys.map((k,i)=>k+'='+w[i].toFixed(2)).join(' '));
