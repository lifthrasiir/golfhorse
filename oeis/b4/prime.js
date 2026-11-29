// usage: node b4/prime.js tmpl prog primefile — ideal cost (bytes b141) of prog alone vs after priming on primefile text
const fs=require('fs');const {trace}=require('../build/lib3.js');
const [,,tf,pf,qf]=process.argv;const T=fs.readFileSync(tf,'utf8');const P=fs.readFileSync(pf,'utf8');const Pr=fs.readFileSync(qf,'utf8');
const a=trace(T,P);const r=trace(T,Pr+P);let id=0;const n=Pr.length*7;for(let j=n;j<r.Q.length;j++)id-=Math.log2(r.bits[j]?r.Q[j]:1-r.Q[j]);
console.log('plain',(a.ideal/Math.log2(141)).toFixed(1),'primed',(id/Math.log2(141)).toFixed(1));
