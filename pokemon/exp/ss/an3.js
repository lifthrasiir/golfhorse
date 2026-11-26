const {fit}=require('./an.js');const n=x=>x===''?undefined:+x;
const G={
 cur:(k,L,j)=>[k,L>5||L,j],
 jL:(k,L,j)=>[k,n(L)>n(j),j],
 jL1:(k,L,j)=>[k,n(L)>n(j)+1,j],
 jLd:(k,L,j)=>[k,n(L)>n(j)||L,j],
 jLd1:(k,L,j)=>[k,n(L)>n(j)+1||L,j],
 jLd2:(k,L,j)=>[k,n(L)>n(j)+2||L,j],
 Lb2:(k,L,j)=>[k,L>2,j], Lb3:(k,L,j)=>[k,L>3,j],
 L2_5:(k,L,j)=>[k,L>2,L>5,j],
 L1_4:(k,L,j)=>[k,L>1,L>4,j],
 Ldiv2:(k,L,j)=>[k,n(L)>>1,j],Ldiv3:(k,L,j)=>[k,n(L)/3|0,j],
 Ldiv2c:(k,L,j)=>[k,n(L)>7||n(L)>>1,j],
};
const sel=process.argv[3]?process.argv[3].split(','):Object.keys(G);
for(const nm of sel){const r=fit(G[nm]);console.log(nm.padEnd(16),'cont',r.cont.toFixed(1),'q',r.data.toFixed(1),'nk',r.nk,'tot',r.total.toFixed(1))}
