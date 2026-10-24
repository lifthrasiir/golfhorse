// per-line cost (chars) under the fast proxy of the current decoder model
const {cost}=require('./fast.js');const T=require('fs').readFileSync(process.argv[2],'utf8');
const per=[];const tot=cost(T,{per});let i=0;const rows=[];
for(const l of T.split('\n')){let b=0;for(let j=0;j<=l.length;j++)b+=per[i+j]||0;i+=l.length+1;rows.push([b/7,l])}
(process.argv[3]=='sort'?rows.slice().sort((x,y)=>y[0]-x[0]):rows).forEach(r=>console.log(r[0].toFixed(1).padStart(6),r[1].slice(0,120)));
console.error('total',tot.toFixed(1));
