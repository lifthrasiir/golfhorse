const A=require('./an.js');const g=eval(process.env.G||'(k,L,j)=>[k,L>2,L>5,j]');
for(const s of process.argv.slice(3)){const [nl,f]=s.split(':');A.P.nl=+nl;A.P.wb=Math.log2(nl);A.P.lev=new Function('m','return '+f);
 let z=0;for(let i=0;i<A.P.nl;i++)if(!A.P.lev(i))z=1;const r=A.fit(g);console.log(s.padEnd(14),z?'ZERO':'',r.data.toFixed(1),r.nk,r.total.toFixed(1))}
