const {run}=require('./mix.js');
const L=p=>p.slice(-1),L2=p=>p.slice(-2),L3=p=>p.slice(-3),D=p=>Math.min(p.length,3);
const base=[e=>e.k,e=>L(e.path)+e.k,e=>L2(e.path)+e.k,e=>D(e.path)+':'+e.k];
const sets={
 base,
 '+end':[...base,e=>(e.k>0&&e.end)+':'+e.k],
 '+endl1':[...base,e=>(e.k>0&&e.end)+L(e.path)+':'+e.k],
 '+endnc':[...base,e=>(e.k>0&&e.end)+':'+Math.min(e.nc,2)+':'+e.k],
 '+l3':[...base,e=>L3(e.path)+e.k],
 '+endnc+l3':[...base,e=>(e.k>0&&e.end)+':'+Math.min(e.nc,2)+':'+e.k,e=>L3(e.path)+e.k],
 '+endnc+l3+last':[...base,e=>(e.k>0&&e.end)+':'+Math.min(e.nc,2)+':'+e.k,e=>L3(e.path)+e.k,e=>e.last+':'+e.k],
};
for(const [n,s] of Object.entries(sets))for(const lr of [0.003,0.006])console.log(n,lr,run(s,{lr,d:0.6}).toFixed(0), run(s,{lr,d:0.6,mctx:e=>e.k}).toFixed(0));
