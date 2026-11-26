const {fitm}=require('./an.js');const n=x=>x===''?-1:+x;const J=j=>+j<0||j=='NaN'?'d':j;
const G={
 base:[(k,L,j)=>[k,L>2,L>5,j]],
 add_kj_dj:[(k,L,j)=>[k,J(j)],(k,L,j)=>[L>2,L>5,j]],
 add_kj_Lj:[(k,L,j)=>[k,J(j)],(k,L,j)=>[L>5||L,j]],
 add_kj_kd:[(k,L,j)=>[k,J(j)],(k,L,j)=>[k,L>2,L>5]],
 add_kj_Ld:[(k,L,j)=>[k,J(j)],(k,L,j)=>[L>5||L]],
 add_kj_kL:[(k,L,j)=>[k,J(j)],(k,L,j)=>[k,L>5||L]],
 add_kdj_L:[(k,L,j)=>[k,L>2,L>5,j],(k,L,j)=>[L>5||L,j]],
};
for(const [nm,g] of Object.entries(G)){const r=fitm(g);console.log(nm.padEnd(16),'cont',r.cont.toFixed(1),'q',r.data.toFixed(1),'nk',r.nk,'tot',r.total.toFixed(1))}
