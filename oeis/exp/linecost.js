// usage: node exp/linecost.js prog.js [tmpl] — per-line cost (bytes) under the real model, via trace.
const fs=require('fs');const {trace}=require(process.env.LIB||'../build/lib.js');
const [,,pf,tf=__dirname+'/../entry.tmpl.js']=process.argv;const P=fs.readFileSync(pf,'utf8');
const {bits,Q,ideal7,ideal}=trace(fs.readFileSync(tf,'utf8'),P);
const cc=[];for(let i=0;i<P.length;i++){let s=0;for(let k=0;k<7;k++){const j=i*7+k;s-=Math.log2(bits[j]?Q[j]:1-Q[j])}cc.push(s/8)}
let st=0;const L=P.split('\n');let pos=0;
for(const l of L){const c=cc.slice(pos,pos+l.length+1).reduce((a,b)=>a+b,0);console.log(c.toFixed(1).padStart(7),(c/(l.length+1)*8).toFixed(2),l.slice(0,100));pos+=l.length+1}
console.error('total',(ideal7||ideal/7)*7/8);
