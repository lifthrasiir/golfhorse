const fs=require('fs');const {trace}=require('./lib.js');
const t=fs.readFileSync(process.argv[2],'utf8');process.env.ORD=t.match(/'([a-z]{26})'/)[1];
const {D}=require('../exp/h1.js');const r=trace(t);
const H=new Float32Array(fs.readFileSync('../exp/costH.bin').buffer.slice(0));
const g={};r.Q.forEach((p,j)=>{const d=D[j];const c=-Math.log2(r.bits[j]?p:1-p);const k=d.t+(d.t==1?'e'+d.e+'k'+Math.min(d.k,3)+'b'+d.b:'')+(d.t==0?'b'+d.b:'');(g[k]=g[k]||[0,0,0]);g[k][0]+=c/7;g[k][1]+=H[j]/7;g[k][2]++});
for(const k of Object.keys(g).sort())console.log(k,g[k].map(x=>x.toFixed(0)).join(' '));
