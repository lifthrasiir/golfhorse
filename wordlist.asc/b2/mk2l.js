// 2-layer mixer variant generator: node b2/mk2l.js base out LR1 LR2 SEL INIT
const fs=require('fs');let [,, base, out, LR1, LR2, SEL, INIT]=process.argv;
let t=fs.readFileSync(base,'utf8');
const old1='t=0,p,b,e,j,v,u)=>{for(v of w)for(j=32;j--;)t+=v[j]*q[j];';
const new1=`t=0,p,b,e,j,v,u,r=w.map(v=>{for(u=0,j=32;j--;)u+=v[j]*q[j];return u}),W=z[u='W'+${SEL}]=z[u]||r.map(_=>${INIT}))=>{for(j=10;j--;)t+=W[j]*r[j];`;
if(!t.includes(old1))throw 1; t=t.replace(old1,new1);
const old2='e=(b-p)/23e2;for(v of w)for(j=32;j--;)v[j]+=e*q[j];';
const new2=`e=(b-p)/${LR2};for(j=10;j--;)W[j]+=e*r[j];w.map((v,k)=>{for(e=(b-1/(1+Math.exp(-r[k])))/${LR1},j=32;j--;)v[j]+=e*q[j]});`;
if(!t.includes(old2))throw 2; t=t.replace(old2,new2);
fs.writeFileSync(out,t);
