const {H}=require('./hk.js');const {CD}=require('./cd.js');
const mode=process.argv[2];
let fn,init;
if(mode=='g'){ // global a0,a1 (inc=1)
 fn=p=>H({P:()=>[p[0],p[1]],I:()=>1});init=[.4,.2];}
if(mode=='j'){ // per-input a0,a1
 fn=p=>H({P:J=>[p[2*J],p[2*J+1]],I:()=>1});init=Array(6).fill([.4,.2]).flat();}
if(mode=='k'){ // per-kind a0,a1
 fn=p=>H({P:(J,k)=>[p[2*k],p[2*k+1]],I:()=>1});init=Array(3).fill([.4,.2]).flat();}
if(mode=='jI'){ // per-input a0,a1 plus 0-side inc weight
 fn=p=>H({P:J=>[p[3*J],p[3*J+1]],I:(J,k,b)=>b?1:p[3*J+2]});init=Array(6).fill([.4,.2,1]).flat();}
if(mode=='kI'){fn=p=>H({P:(J,k)=>[p[3*k],p[3*k+1]],I:(J,k,b)=>b?1:p[3*k+2]});init=Array(3).fill([.4,.2,1]).flat();}
const [b,p]=CD(fn,init);console.log(mode,b.toFixed(2),p.map(x=>+x.toPrecision(3)).join(','));
