// node fbuild.js q.json TH[,TH..] [alpha] -> tries tail identifiers, prints best payload; writes fout_<bytes>.js
const fs=require('fs'),f=require('./fenc.js');
const q=JSON.parse(fs.readFileSync(process.argv[2],'utf8'));
const THS=(process.argv[3]||'3e5').split(','),alpha=process.argv[4]||'_oeaiusrylhtnpgwcmkbdqvjfzx';
const IDS='EGHIJKLMNOPSTUVWYZadefgknopqruwx_';
let best=null;
for(const th of THS){
  const tmpl=f.TMPL(th,alpha);const T=f.trace(tmpl,q);
  const nR=T.ty.filter(x=>x==0).length;
  const B0=f.backward(T,null);if(B0.fail!==undefined){console.log(th,'bw fail');continue;}
  if(!f.forward(T,B0,null,(a,b)=>a)){console.log(th,'no free encoding, fail at op',f.forward.fail);continue;}
  for(const id of IDS){
    const tail=tmpl.slice(tmpl.indexOf('/*DATA*/')+6).replace('V=1','='+'1').replace(/^\*\/=1/,'*/'+id+'=1');
    const prog=tmpl.split('V').join(id); if(id!='V'&&tmpl.includes(id+'')&&/[A-Za-z_$]/.test(id)){}
    for(let p=nR-14;p<=nR;p++){
      const forced=new Map();for(let r=p;r<nR;r++){const c=tail.charCodeAt(r-p);forced.set(r,c+14);}
      const B=f.backward(T,forced);if(B.fail!==undefined)continue;
      const dg=f.forward(T,B,forced,(a,b)=>a);if(!dg)continue;
      const pk=f.pack(dg.slice(0,p));if(!pk)continue;
      if(!best||pk.bytes<best.bytes){best={bytes:pk.bytes,th,id,p,str:pk.str,tmpl};console.log('th',th,'id',id,'p',p,'bytes',pk.bytes);}
      break;
    }
  }
}
if(best){
  let prog=best.tmpl.replace('V=1,2,3]',best.id+'=1,2,3]').replace('V*=(',best.id+'*=(').replace('++V)','++'+best.id+')');
  prog=prog.replace('/*DATA*/',()=>'/*'+best.str+'*/');
  const fn='fout_'+Buffer.byteLength(prog)+'.js';fs.writeFileSync(fn,prog);console.log('wrote',fn,Buffer.byteLength(prog));
}
