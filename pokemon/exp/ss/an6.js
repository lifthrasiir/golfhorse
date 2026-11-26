const {fit}=require('./an.js');const n=x=>x===''?undefined:+x;
const G={
 cur:(k,L,j,a,b)=>[k,L>5||L,j],
 c1:(k,L,j,a,b)=>[k,L>5||L,j,a],
 c1_j3:(k,L,j,a,b)=>[k,L>5||L,j,j==3&&a],
 c1_j23:(k,L,j,a,b)=>[k,L>5||L,j,j>1&&a],
 c1_j123:(k,L,j,a,b)=>[k,L>5||L,j,j>0&&a],
 c1_E:(k,L,j,a,b)=>[k,L>5||L,j,k=='E'&&a],
 c1_noE:(k,L,j,a,b)=>[k,L>5||L,j,k!='E'&&a],
 c1_Lfalse:(k,L,j,a,b)=>[k,L>5||L,j,k=='false'&&a],
 c1_Lempty:(k,L,j,a,b)=>[k,L>5||L,j,k==''&&a],
 c1_noLa:(k,L,j,a,b)=>[k,a=='true'?0:L>5||L,j,a],
 c1_L2a:(k,L,j,a,b)=>[k,a=='true'?L>2:L>5||L,j,a],
 c1_L2:(k,L,j,a,b)=>[k,L>2,j,a],
 c1_L25:(k,L,j,a,b)=>[k,L>2,L>5,j,a],
 c1_L3:(k,L,j,a,b)=>[k,L>3||L,j,a],
 c0:(k,L,j,a,b)=>[k,L>5||L,j,b],
 c0_L2:(k,L,j,a,b)=>[k,L>2,j,b],
};
const sel=process.argv[3]?process.argv[3].split(','):Object.keys(G);
for(const nm of sel){const r=fit(G[nm]);console.log(nm.padEnd(16),'cont',r.cont.toFixed(1),'q',r.data.toFixed(1),'nk',r.nk,'tot',r.total.toFixed(1))}
