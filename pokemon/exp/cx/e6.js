const {H}=require('./hk.js');const {CD}=require('./cd.js');
const mode=process.argv[2];let fn,init;
const g=(J)=>J==0?0:J<4?1:2;
if(mode=='g3'){fn=p=>H({P:J=>[p[2*g(J)],p[2*g(J)+1]],I:()=>1});init=Array(3).fill([.4,.2]).flat();}
if(mode=='j0'){fn=p=>H({P:J=>J?[p[2],p[3]]:[p[0],p[1]],I:()=>1});init=[.4,.2,.4,.2];}
if(mode=='jinc'){fn=p=>H({P:J=>[.4,.2],I:(J,k,b)=>p[J]});init=Array(6).fill(1);}
const [b,p]=CD(fn,init);console.log(mode,b.toFixed(2),p.map(x=>+x.toPrecision(3)).join(','));
