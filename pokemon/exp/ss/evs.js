const fs=require('fs');const {evalT}=require('./sb.js');
const base=fs.readFileSync(process.argv[2]||'best.tmpl.js','utf8');
const OPT={full:1,passes:8,iters:300,ckpt:[200,300,400,600,1000]};const V=require(require('path').resolve(process.argv[3]));
const r0=evalT(base,OPT);const out=[['base',r0]];
for(const [n,reps] of Object.entries(V)){let t=base,ok=1;for(const [x,y] of reps){if(!t.includes(x)){console.log(n,'MISSING',x);ok=0;break}t=t.split(x).join(y)}if(!ok)continue;
  try{out.push([n,evalT(t,OPT)])}catch(e){console.log(n,'ERR',(e+'').slice(0,80))}}
out.sort((a,b)=>a[1].all-b[1].all);
for(const [n,r] of out.slice(0,+process.argv[4]||15))console.log(n.padEnd(34),'quant',r.data.toFixed(1),'nk',r.nk,'side',r.side.toFixed(1),'code',r.code,'TOTAL',r.all.toFixed(1),(r.all-r0.all).toFixed(1));
