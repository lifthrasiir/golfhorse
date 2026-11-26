// usage: node b3/apply.js in.js variants.json out.js — applies all replacements of all variants in order; reports misses.
const fs=require('fs');const [,,i,v,o]=process.argv;let p=fs.readFileSync(i,'utf8');let bad=0;
for(const [lab,reps] of JSON.parse(fs.readFileSync(v,'utf8')))for(const [a,b] of reps){const n=p.split(a).length-1;if(n!==1){bad++;console.log('MISS',lab,n,JSON.stringify(a).slice(0,100));continue}p=p.replace(a,()=>b)}
fs.writeFileSync(o,p);console.log('applied, misses',bad);
