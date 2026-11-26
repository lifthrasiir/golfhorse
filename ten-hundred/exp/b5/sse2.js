const sb=require('../../build/sb.js');const fs=require('fs');
const P=sb.parse(fs.readFileSync(process.argv[2],'utf8'));const D=sb.dump(P);const r=sb.optimize(D,P,{full:1,passes:8,iters:400});
const L=[...Array(P.nl)].map((_,i)=>P.lev(i));const w=D.keys.map(k=>L[r.levels[k]]);const bits=P.bits;
// capture s,u,K per decision
let t=P.tmpl.replace(sb.RN,'0').replace(sb.WR,'(1e-9)').replace(sb.DEC,'(b=!!T[I++],CX.push([s,u+"",K+""]),b)');
const CX=[];new Function('T','CX','console','var I=0;'+t)(bits,CX,{log:()=>{}});
const dots=D.rows.map(row=>{let d=0;for(let i=0;i<row.length;i+=2)d+=w[row[i]]*row[i+1];return d});
const H=(p,b)=>-Math.log2(b?p:1-p);
function run(kf,k,n0,w2){const T=new Map();let tot=0;dots.forEach((d,n)=>{const bk=Math.round(d*k),key=kf(CX[n])+'|'+bk;let z=T.get(key);if(!z){const q=1/(1+Math.exp(-bk/k));T.set(key,z=[n0*(1-q),n0*q])}
 const ps=z[1]/(z[0]+z[1]),p=1/(1+Math.exp(-d));const f=Math.min(Math.max((p+ps*w2)/(1+w2),1e-6),1-1e-6);tot+=H(f,bits[n]);z[bits[n]]+=1});return tot/7}
const KF={K:c=>c[2],K1:c=>c[2]+c[0].slice(-1),Ku1:c=>c[2]+c[1].slice(-1),Ku2:c=>c[2]+c[1].slice(-2),Kd:c=>c[2]+c[0].length,T:c=>c[2][0]+c[0].slice(-1)};
for(const [nm,kf] of Object.entries(KF)){let b=[1e9];for(const k of [.5,1,2])for(const n0 of [2,4,8,16])for(const w2 of [.25,.5,1,2]){const c=run(kf,k,n0,w2);if(c<b[0])b=[c,k,n0,w2]}console.log(nm,b.map(x=>+x.toFixed(2)).join(' '))}
