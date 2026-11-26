const {fit}=require('./an.js');const n=x=>x===''?-1:+x;
const G={
 cur:(k,L,j)=>[k,n(L)>1,j],
 dcap5:(k,L,j)=>[k,n(L)>1,+j<-5?(+j%2?'a':'b'):j],
 dcap7:(k,L,j)=>[k,n(L)>1,+j<-7?(+j%2?'a':'b'):j],
 dcap4:(k,L,j)=>[k,n(L)>1,+j<-4?(+j%2?'a':'b'):j],
 dkm:(k,L,j)=>[+j<0?'':k,n(L)>1,j],
 dkmE:(k,L,j)=>[+j<0&&k!='E'?'':k,n(L)>1,j],
 L1o:(k,L,j)=>[k,+j>0&&n(L)>1,j],
 L1o3:(k,L,j)=>[k,+j>2&&n(L)>1,j],
 L1o0:(k,L,j)=>[k,+j==0&&n(L)>1,j],
 L1k:(k,L,j)=>[k,k!='E'&&n(L)>1,j],
};
for(const [nm,g] of Object.entries(G)){const r=fit(g);console.log(nm.padEnd(16),'cont',r.cont.toFixed(1),'q',r.data.toFixed(1),'nk',r.nk,'tot',r.total.toFixed(1))}
