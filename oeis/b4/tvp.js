// usage: node b4/tvp.js prog.js variants.js base.tmpl — parallel b4/tvi.js (ideal payload only, no build), J workers (default 12).
const fs=require('fs'),path=require('path'),cp=require('child_process');
if(process.argv[2]=='--worker'){const {trace}=require('../build/lib3.js');const P=fs.readFileSync(process.argv[3],'utf8');
 process.on('message',t=>{let r;try{r=trace(t,P).ideal/Math.log2(141)}catch(e){r='ERR '+String(e).slice(0,80)}process.send(r)});return}
const [,,pf,vf,tb]=process.argv;const B=fs.readFileSync(tb,'utf8').replace(/\n$/,'');
const jobs=[['base',B]];
for(const [lab,reps] of require(path.resolve(vf))){let q=B,bad;for(const [a,c] of reps){if(q.split(a).length!==2){bad=a;break}q=q.replace(a,()=>c)}
 if(bad)console.log(lab,'PATTERN',bad);else jobs.push([lab,q])}
const J=Math.min(+process.env.J||12,jobs.length);const res={};let k=0,base;
const W=[...Array(J)].map(()=>cp.fork(__filename,['--worker',pf]));
const next=w=>{if(k>=jobs.length){w.kill();return}const [lab,t]=jobs[k++];w.once('message',r=>{
 if(lab=='base'){base=r;console.log('base',r.toFixed(1))}else res[lab]=r;
 if(base!==undefined)for(const l of Object.keys(res)){const r=res[l];console.log(l.padEnd(24),typeof r=='number'?(r-base).toFixed(1):r);delete res[l]}
 next(w)});w.send(t)};
W.forEach(next);
