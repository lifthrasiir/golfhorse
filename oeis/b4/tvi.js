// usage: node b4/tvi.js prog.js variants.js base.tmpl — like b3/tv.js but ideal payload only (no build/pack); in-process.
const fs=require('fs'),path=require('path');const {trace}=require('../build/lib3.js');
const [,,pf,vf,tb]=process.argv;const P=fs.readFileSync(pf,'utf8');const B=fs.readFileSync(tb,'utf8').replace(/\n$/,'');
const id=t=>{try{return trace(t,P).ideal/Math.log2(141)}catch(e){return 'ERR '+String(e).slice(0,100)}};
const b=id(B);console.log('base',b.toFixed(1));
for(const [lab,reps] of require(path.resolve(vf))){let q=B,bad;for(const [a,c] of reps){if(q.split(a).length!==2){bad=a;break}q=q.replace(a,()=>c)}
 if(bad){console.log(lab,'PATTERN',bad);continue}const r=id(q);console.log(lab.padEnd(24),typeof r=='number'?(r-b).toFixed(1):r)}
