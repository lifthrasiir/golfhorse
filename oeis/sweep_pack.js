// node sweep_pack.js variants.js — apply pure-code substitutions to entry's unpacked code, RegPack each, combine winners greedily
const fs=require('fs');const {pack}=require('./build/pack.js');
const e=fs.readFileSync('entry.js','latin1');const k=e.indexOf('*/0;')+4;
const code=new Function('with(this){'+e.slice(k).replace(/eval\((\w)\)$/,'return $1')+'}').call({});
const V=require(require('path').resolve(process.argv[2]));
const sub=(c,reps)=>{for(const [x,y] of reps){if(!c.includes(x))return null;c=c.split(x).join(y)}return c};
const base=pack(code).length;console.log('base',code.length,base);
const res=[];
for(const [n,reps] of Object.entries(V)){const c=sub(code,reps);if(!c){console.log(n,'MISSING');continue}const p=pack(c).length;res.push([n,p-base]);console.log(n,c.length-code.length,p-base)}
// greedy combine
let cur=code,curp=base,used=[];
for(const [n] of res.sort((a,b)=>a[1]-b[1])){const c=sub(cur,V[n]);if(!c)continue;const p=pack(c).length;if(p<curp){cur=c;curp=p;used.push(n)}}
console.log('combined',used.join(','),curp-base);fs.writeFileSync(process.argv[3]||'/dev/null',cur);
