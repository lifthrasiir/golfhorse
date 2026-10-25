// node build/evs2.js base.tmpl.js variants.js  -- variants.js exports {name:[[from,to],...]}
const fs=require('fs');const {trace}=require('./lib2.js');
const base=fs.readFileSync(process.argv[2],'utf8');const V=require(require('path').resolve(process.argv[3]));
const r0=trace(base);console.log('base',r0.ideal7.toFixed(1),r0.code,r0.total.toFixed(1));
for(const [n,reps] of Object.entries(V)){let t=base;let ok=1;for(const [x,y] of reps){if(!t.includes(x)){console.log(n,'MISSING',x);ok=0;break}t=t.split(x).join(y)}
  if(!ok)continue;try{const r=trace(t);console.log(n,r.ideal7.toFixed(1),r.code,r.total.toFixed(1),(r.total-r0.total).toFixed(1))}catch(e){console.log(n,'ERR',e+'')}}
