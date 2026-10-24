const {run}=require('./cm.js');
const vow=c=>/[aeiouy]/.test(c)?0:1;
const ctx=(s,K)=>[K,1+s.slice(-1)+K,2+s.slice(-2)+K,3+s.slice(-3)+K,4+s.slice(-4)+K,'d'+s.length+K,'c'+[...s.slice(-4)].map(vow).join('')+K];
const mixes={k0:K=>K[0],K:K=>K,k0d:(K,s)=>K[0]+Math.min(s.length,6),Kd:(K,s)=>K+Math.min(s.length,4),k0l:(K,s)=>K[0]+s.slice(-1),one:K=>0};
for(const [n,m] of Object.entries(mixes))console.log(n,run({ctx,mix:m}).bytes.toFixed(1));
for(const lr of [.005,.01,.03,.05])console.log('lr',lr,run({ctx,lr}).bytes.toFixed(1));
for(const d of [.5,1,2,3])console.log('d',d,run({ctx,d}).bytes.toFixed(1));
for(const lim of [20,50,127])console.log('lim',lim,run({ctx,lim}).bytes.toFixed(1));
for(const w0 of [.15,.2,.4])console.log('w0',w0,run({ctx,w0}).bytes.toFixed(1));
