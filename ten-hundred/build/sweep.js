const fs=require('fs');const {evalT}=require('./evalt.js');
const T=fs.readFileSync(process.argv[2],'utf8');
const subs=JSON.parse(process.argv[3]); // [[from,[to1,to2..]],...]  cartesian
let combos=[[T,'']];
for(const [from,tos] of subs){const nc=[];for(const [t,d] of combos)for(const to of tos){if(!t.includes(from))throw 'missing '+from;nc.push([t.split(from).join(to),d+' '+to])}combos=nc}
const res=combos.map(([t,d])=>{try{const r=evalT(t);return [r.total,r.ideal7,r.code,d]}catch(e){return [1e9,0,0,d+' ERR '+e]}}).sort((a,b)=>a[0]-b[0]);
for(const r of res.slice(0,+process.env.N||15))console.log(r[0].toFixed(1),r[1].toFixed(1),r[2],r[3]);
