const {run,O,LN}=require('./cm2.js');const T=require('fs').readFileSync(process.argv[2]||__dirname+'/../src/p3.js','utf8');
const lc=s=>LN(s).slice(0,2)+'|'+O(1)(s);const P=(s,c)=>[c,'P'+O(1)(s)];
const mk=(js,extra=[])=>({a:1/4,lim:30,sel:P,nsel:2,ctx:s=>[...js.map(j=>O(j)(s)),...extra.map(f=>f(s))]});
const V={
 ref:mk([0,1,2,3,4,5],[lc]),
 no0:mk([1,2,3,4,5],[lc]),
 o12346:mk([1,2,3,4,6],[lc]),
 o123456:mk([1,2,3,4,5,6],[lc]),
 o01234567:mk([0,1,2,3,4,5,6,7],[lc]),
 lc1:mk([0,1,2,3,4,5],[s=>LN(s).slice(0,1)+'|'+O(1)(s)]),
 lc2b:mk([0,1,2,3,4,5],[lc,s=>LN(s).slice(0,2)+'|'+O(2)(s)]),
};
const ks=(process.argv[3]||Object.keys(V).join()).split(',');
for(const k of ks)console.log(k,run(T,V[k]).bytes.toFixed(1));
