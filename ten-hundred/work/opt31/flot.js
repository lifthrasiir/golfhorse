// node flot.js q.json TH maxCost [alpha] -- lottery over single/double weight-level perturbations
const fs=require('fs'),f=require('./fenc.js');
const q0=JSON.parse(fs.readFileSync(process.argv[2],'utf8'));
const th=process.argv[3]||'3e5',maxc=+(process.argv[4]||1),alpha=process.argv[5]||'_oeaiusrylhtnpgwcmkbdqvjfzx';
const tmpl=f.TMPL(th,alpha);
function info(T){let s=0,R=8;const{ty,a1,a2}=T;let Rc=8;
  // recompute probabilities: p1 = y/R_before
  for(let k=0;k<ty.length;k++){if(ty[k]==0)Rc*=142;else if(ty[k]==1){Rc/=8;s+=Math.log(8);}else{const y=a1[k];s-=Math.log(a2[k]?y/Rc:1-y/Rc);Rc=a2[k]?y:Rc-y;}}
  return s/Math.log(142);}
const T0=f.trace(tmpl,q0);const base=info(T0);console.log('base info',base.toFixed(3),'reads',T0.ty.filter(x=>x==0).length);
const keys=Object.keys(q0);const cands=[];
for(const k of keys)for(let m=0;m<8;m++)if(m!=q0[k]){const q={...q0,[k]:m};const T=f.trace(tmpl,q);const c=info(T)-base;if(c<maxc)cands.push([c,q,T]);}
cands.sort((a,b)=>a[0]-b[0]);console.log('singles under',maxc,cands.length);
let ok=0;
for(const [c,q,T] of cands){const B=f.backward(T,null);if(B.fail!==undefined)continue;const dg=f.forward(T,B,null,(a,b)=>a);
  if(dg){ok++;console.log('OK',c.toFixed(3),JSON.stringify(q));fs.writeFileSync('q_ok_'+ok+'.json',JSON.stringify(q));if(ok>=5)break;}}
console.log('done ok',ok);
