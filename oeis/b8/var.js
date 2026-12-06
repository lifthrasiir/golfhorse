// usage: node b8/var.js base.tmpl.js variants.js  -- variants.js exports [[name,[[from,to],...]],...]; prints packed size per variant
const fs=require('fs');const {pack}=require('../build/pack.js');
const base=fs.readFileSync(process.argv[2],'utf8').replace(/\n$/,'');
const V=require(require('path').resolve(process.argv[3]));
const ps=t=>{t=t.replace(/LEN/g,9113);const k=t.indexOf('*/0;')+4;return [pack(t.slice(k),32).length,t.length-k]};
const [b0]=ps(base);console.log('base',b0);
for(const [n,reps] of V){let t=base,ok=true;for(const [a,b] of reps){if(!t.includes(a)){ok=false;break}t=t.split(a).join(b)}
 if(!ok){console.log(n,'NOMATCH');continue}const [p,r]=ps(t);console.log((p-b0>=0?'+':'')+(p-b0),p,r,n)}
