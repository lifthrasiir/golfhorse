const {H}=require('./hk.js');const {CD}=require('./cd.js');
const mode=process.argv[2];let fn,init;
const gr=J=>J==0?0:J<4?1:2;
if(mode=='o0k'){fn=p=>H({P:(J,k)=>J?[.4,.2]:[p[2*k],p[2*k+1]],I:(J,k,b)=>b?1:p[6]});init=[.4,.2,.4,.2,.4,.2,.6];}
if(mode=='depk'){fn=p=>H({P:(J,k)=>J>3?[p[2*k],p[2*k+1]]:[.4,.2],I:(J,k,b)=>b?1:p[6]});init=[.4,.2,.4,.2,.4,.2,.6];}
if(mode=='g3I'){fn=p=>H({P:(J,k)=>[p[2*gr(J)],p[2*gr(J)+1]],I:(J,k,b)=>b?1:p[6]});init=[.4,.2,.4,.2,.4,.2,.6];}
const [b,p]=CD(fn,init,{steps:[1,.5]});console.log(mode,b.toFixed(2),p.map(x=>+x.toPrecision(3)).join(','));
