// node flot2.js q.json TH -- every single perturbation: cost delta + whether a free encoding exists
const fs=require('fs'),f=require('./fenc.js');
const q0=JSON.parse(fs.readFileSync(process.argv[2],'utf8'));const th=process.argv[3]||'3e5';const alpha=process.argv[4]||'_oeaiusrylhtnpgwcmkbdqvjfzx';
const tmpl=f.TMPL(th,alpha);
function info(T){let s=0,Rc=8;const{ty,a1,a2}=T;
  for(let k=0;k<ty.length;k++){if(ty[k]==0)Rc*=142;else if(ty[k]==1){Rc/=8;s+=Math.log(8);}else{const y=a1[k];s-=Math.log(a2[k]?y/Rc:1-y/Rc);Rc=a2[k]?y:Rc-y;}}
  return s/Math.log(142);}
module.exports={info};
if(require.main===module){
const base=info(f.trace(tmpl,q0));const res=[];
for(const k of Object.keys(q0))for(let m=0;m<8;m++){if(m==q0[k])continue;const q={...q0,[k]:m};const T=f.trace(tmpl,q);const B=f.backward(T,null);
  const ok=B.fail===undefined&&!!f.forward(T,B,null,(a,b)=>a);res.push([info(T)-base,ok,k,m]);}
res.sort((a,b)=>a[0]-b[0]);for(const r of res.slice(0,40))console.log(r[0].toFixed(3),r[1]?'OK':'--',r[2],r[3]);
console.log('ok total',res.filter(r=>r[1]).length,'/',res.length);}
