// usage: node b4/remap.js prog.js tmpl K... — ideal payload when chars are emitted as fromCharCode(o*K+C&127) (sweeps C or K)
const fs=require('fs');const {DEC,RN}=require('../build/lib3.js');
const [,,pf,tf,mode]=process.argv;const P=fs.readFileSync(pf,'utf8');const T0=fs.readFileSync(tf,'utf8').replace(/\n$/,'');
function cost(K,C){const inv=[];for(let v=0;v<128;v++)inv[(v*K+C)&127]=v;
 const bits=[];for(const ch of P){const v=inv[ch.charCodeAt()];for(let k=6;k>=0;k--)bits.push(v>>k&1)}
 const t=T0.replace('String.fromCharCode(o-128)','String.fromCharCode(o*'+K+'+'+C+'&127)').replace(/o==168/,'s.slice(-1)=="("').replace(/o==169/,'s.slice(-1)==")"');
 const tr=t.replace(DEC,'(b=!!T[I++],Q.push(p),b)').replace(RN,(m,a)=>a+';').replace(/eval\(s\)(\}?)$/,'OUT(s)$1').replace(/LEN/g,P.length-1);
 const Q=[];let got;new Function('T','Q','OUT',"var I=0;"+tr)(bits,Q,s=>got=s);if(got!==P)throw 'mismatch';
 let id=0;Q.forEach((p,j)=>id-=Math.log2(bits[j]?p:1-p));return id/Math.log2(141)}
const Ks=process.argv.slice(5).map(Number);
for(const K of Ks){const Cs=mode=='C'?[...Array(128).keys()].filter(c=>c%16==+process.env.CJ):[0];for(const C of Cs)console.log(K,C,cost(K,C).toFixed(1))}
