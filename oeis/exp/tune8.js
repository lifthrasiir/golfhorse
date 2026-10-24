const {run}=require('./cm4.js');const {O,LN}=require('./cm2.js');const T=require('fs').readFileSync(process.argv[2]||__dirname+'/../src/p3.js','utf8');
const lc=s=>LN(s).slice(0,2)+'|'+O(1)(s);const P=(s,c)=>[c,'P'+O(1)(s)];
const base={a:1/4,sel:P,nsel:2,ctx:s=>[...[0,1,2,3,4,5].map(j=>O(j)(s)),lc(s)]};
const V={
 half30:{...base,up:(n,b)=>{n[b]++;if(n[0]+n[1]>30){n[0]/=2;n[1]/=2}}},
 ownhalf30:{...base,up:(n,b)=>{if(++n[b]>30){n[0]/=2;n[1]/=2}}},
 ownhalf20:{...base,up:(n,b)=>{if(++n[b]>20){n[0]/=2;n[1]/=2}}},
 own97:{...base,up:(n,b)=>{n[b]=n[b]*.97+1}},
 own93:{...base,up:(n,b)=>{n[b]=n[b]*.93+1}},
 both95:{...base,up:(n,b)=>{n[0]*=.95;n[1]*=.95;n[b]++}},
 both97:{...base,up:(n,b)=>{n[0]*=.97;n[1]*=.97;n[b]++}},
 opp:{...base,up:(n,b)=>{n[b]++;if(n[1-b]>2)n[1-b]=n[1-b]/2+1}},
 cap:{...base,up:(n,b)=>{n[b]=Math.min(n[b]+1,15)}},
};
const ks=(process.argv[3]||Object.keys(V).join()).split(',');
for(const k of ks)console.log(k,run(T,V[k]).bytes.toFixed(1));
