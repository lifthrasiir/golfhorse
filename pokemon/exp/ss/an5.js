const A=require('./an.js');const g=(k,L,j)=>[k,L>5||L,j];
for(const s of process.argv.slice(3)){const [wb,f]=s.split(':');A.P.wb=+wb;A.P.nl=1<<wb;A.P.lev=new Function('m','return '+f);
 let z=0;for(let i=0;i<A.P.nl;i++)if(!A.P.lev(i))z=1;const r=A.fit(g);console.log(s.padEnd(14),z?'ZERO':'',r.data.toFixed(1),r.total.toFixed(1))}
