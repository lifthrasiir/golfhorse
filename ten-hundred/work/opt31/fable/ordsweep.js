// sweep 4-subsets (and some 5-subsets) of orders with the hook sim
const fs=require('fs'),{run}=require('../sim.js');
const t=fs.readFileSync('../base.js','utf8'); const res=[];
const go=(o)=>{const r=run(t.replace('[6,1,2,3]','['+o+']'));res.push([415+(''+o).length-7+r.qc+r.side,''+o,r.qc]);};
const N=[1,2,3,4,5,6,7,8,9];
for(let a=0;a<9;a++)for(let b=a+1;b<9;b++)for(let c=b+1;c<9;c++)for(let d=c+1;d<9;d++){ if(N[a]>2)continue; go([N[d],N[a],N[b],N[c]]);}
res.sort((x,y)=>x[0]-y[0]);for(const r of res.slice(0,12))console.log(r[0].toFixed(2),r[1],r[2].toFixed(2));
