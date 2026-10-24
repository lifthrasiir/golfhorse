const {run}=require('./cm3.js');const {O,LN}=require('./cm2.js');const T=require('fs').readFileSync(process.argv[2]||__dirname+'/../src/p3.js','utf8');
const lc=s=>LN(s).slice(0,2)+'|'+O(1)(s);const P=(s,c)=>[c,'P'+O(1)(s)];
const base={a:1/4,lim:30,sel:P,nsel:2,ctx:s=>[...[0,1,2,3,4,5].map(j=>O(j)(s)),lc(s)]};
const V={
 ref:base,
 apm_c:{...base,apm:(s,c)=>c,aw:.5,ar:.02},
 apm_c1:{...base,apm:(s,c)=>O(1)(s)+c,aw:.5,ar:.02},
 apm_c1w3:{...base,apm:(s,c)=>O(1)(s)+c,aw:.3,ar:.02},
 apm_c1r05:{...base,apm:(s,c)=>O(1)(s)+c,aw:.5,ar:.05},
 apm_c2:{...base,apm:(s,c)=>O(2)(s)+c,aw:.5,ar:.03},
};
const ks=(process.argv[3]||Object.keys(V).join()).split(',');
for(const k of ks)console.log(k,run(T,V[k]).bytes.toFixed(1));
