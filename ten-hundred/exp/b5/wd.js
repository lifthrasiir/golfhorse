const {parse,dump,optimize,cost}=require('../../build/sb.js');const fs=require('fs');
const P=parse(fs.readFileSync(process.argv[2],'utf8'));const D=dump(P);
// continuous fit only
const r=optimize(D,P,{iters:600,passes:0});
const nk=D.keys.length,w=new Float64Array(nk).fill(.2);
// redo the adam fit to get w (copy)
const {rows}=D,bits=P.bits;const m=new Float64Array(nk),v=new Float64Array(nk);
for(let it=1;it<=600;it++){const g=new Float64Array(nk);for(let n=0;n<rows.length;n++){const r=rows[n];let dot=0;for(let i=0;i<r.length;i+=2)dot+=w[r[i]]*r[i+1];const d=1/(1+Math.exp(-dot))-bits[n];for(let i=0;i<r.length;i+=2)g[r[i]]+=d*r[i+1]}
 for(let k=0;k<nk;k++){m[k]=.9*m[k]+.1*g[k];v[k]=.999*v[k]+.001*g[k]*g[k];w[k]-=.01*(m[k]/(1-.9**it))/(Math.sqrt(v[k]/(1-.999**it))+1e-8)}}
console.log('cont',cost(D,P,w).toFixed(1));
console.log(D.keys.map((k,i)=>k+'='+w[i].toFixed(3)).join('  '));
console.log([...w].sort((a,b)=>a-b).map(x=>x.toFixed(2)).join(' '));
