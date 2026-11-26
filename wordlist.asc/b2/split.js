// per-kind cost: node b2/split.js tmpl  (uses cached Q from b2/q/NAME.q if key matches)
const fs=require('fs');const {trace}=require('./lib.js');
const tm=fs.readFileSync(process.argv[2],'utf8');
process.env.ORD=tm.match(/'([a-z]{26})'/)[1];
const {D}=require('../exp/h1.js');
const r=trace(tm);const bt=[0,0,0],cnt=[0,0,0];const byd={};
r.Q.forEach((p,j)=>{const c=-Math.log2(r.bits[j]?p:1-p);bt[D[j].t]+=c;cnt[D[j].t]++;const k=D[j].t+':'+Math.min(D[j].p.length,12);byd[k]=(byd[k]||0)+c;});
const B=Math.log2(144);console.log('E,M,L bytes',bt.map(x=>(x/B)|0).join(','),'counts',cnt.join(','));
console.log(Object.entries(byd).sort().map(([k,v])=>k+'='+(v/B|0)).join(' '));
