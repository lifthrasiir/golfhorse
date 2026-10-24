const fs=require('fs');process.env.ORD='seiarntolcdugpmhbyfvkwzxjq';
const {D}=require('../exp/h1.js');process.env.X='len,pw2,wa0,pw3,pw5,pwe,o2len,vc,fam3';process.env.SX='ko2,ks1l,ko3,ko2l,kpw,kwa';
const cfg=require('../exp/c5.js');
let J=D.findIndex((d,j)=>j>500000&&d.t==1&&d.e==0&&d.k==1);
console.log('harness',D[J].p,cfg.ctxs.map(f=>f(D[J])));
const bits=fs.readFileSync('bits-seiarntolcdugpmhbyfvkwzxjq.bin');
let t=fs.readFileSync('v3.tmpl.js','utf8').replace(/R=\(b=X<\(y=R\*p\|0\)\)\?y:\(X-=y,R-y\)/,'(b=T[I++])').replace(/for\(;R<9e6.*?;(?=R=|\(b)/,'').replace('G=(K,C,U)=>{','G=(K,C,U)=>{if(I==J)DBG(K,C,U);').replace('P=new Float64Array(M=1<<26)','P=new Float64Array(M=1<<16)').replace('N=new Uint8Array(M)','N=new Uint8Array(M)');
try{new Function('T','J','DBG','console','var I=0;'+t)(bits,J,(K,C,U)=>{console.log('tmpl',K,C,U);throw 0},{log(){}})}catch(e){if(e)throw e}
