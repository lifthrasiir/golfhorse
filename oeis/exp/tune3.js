const {run,O,LN}=require('./cm2.js');const T=require('fs').readFileSync(process.argv[2]||__dirname+'/../src/p2.js','utf8');
const B=[0,1,2,3,4,5].map(O);
const V={
 base:{ctx:s=>B.map(f=>f(s))},
 l2c1:{ctx:s=>[...B.map(f=>f(s)),LN(s).slice(0,2)+'|'+O(1)(s)]},
 l2c1h30:{lim:30,ctx:s=>[...B.map(f=>f(s)),LN(s).slice(0,2)+'|'+O(1)(s)]},
 l2c1d9:{d:.9,ctx:s=>[...B.map(f=>f(s)),LN(s).slice(0,2)+'|'+O(1)(s)]},
 l2c1d8:{d:.8,ctx:s=>[...B.map(f=>f(s)),LN(s).slice(0,2)+'|'+O(1)(s)]},
 l2c1d95:{d:.95,ctx:s=>[...B.map(f=>f(s)),LN(s).slice(0,2)+'|'+O(1)(s)]},
 l2c2h30:{lim:30,ctx:s=>[...B.map(f=>f(s)),LN(s).slice(0,2)+'|'+O(2)(s)]},
 l1c2h30:{lim:30,ctx:s=>[...B.map(f=>f(s)),LN(s).slice(0,1)+'|'+O(2)(s)]},
 l2c1Lh30:{lim:30,ctx:s=>[...B.map(f=>f(s)),LN(s).slice(0,2)+'|'+O(1)(s),LN(s).slice(0,2)+'|'+O(3)(s)]},
};
for(const k of (process.argv[3]||Object.keys(V).join()).split(','))console.log(k,run(T,V[k]).bytes.toFixed(1));
