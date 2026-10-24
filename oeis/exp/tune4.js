const {run,O,LN}=require('./cm2.js');const T=require('fs').readFileSync(process.argv[2]||__dirname+'/../src/p2.js','utf8');
const B=[0,1,2,3,4,5].map(O);const lc=s=>LN(s).slice(0,2)+'|'+O(1)(s);
const word=s=>s.match(/\w*$/)[0];
const V={
 ref:{lim:30,ctx:s=>[...B.map(f=>f(s)),lc(s)]},
 selL:{lim:30,ctx:s=>[...B.map(f=>f(s)),lc(s)],sel:(s,c)=>[c,'L'+LN(s).slice(0,1)+c],nsel:2},
 selL2:{lim:30,ctx:s=>[...B.map(f=>f(s)),lc(s)],sel:(s,c)=>[c,'L'+LN(s).slice(0,2)],nsel:2},
 selP:{lim:30,ctx:s=>[...B.map(f=>f(s)),lc(s)],sel:(s,c)=>[c,'P'+O(1)(s)],nsel:2},
 word:{lim:30,ctx:s=>[...B.map(f=>f(s)),lc(s),word(s)]},
 o6:{lim:30,ctx:s=>[...[0,1,2,3,4,5,6].map(j=>O(j)(s)),lc(s)]},
 o0124:{lim:30,ctx:s=>[...[0,1,2,3,4].map(j=>O(j)(s)),lc(s)]},
 lr50:{lr:1/50,lim:30,ctx:s=>[...B.map(f=>f(s)),lc(s)]},
 lr40:{lr:1/40,lim:30,ctx:s=>[...B.map(f=>f(s)),lc(s)]},
 w2:{w0:.2,lim:30,ctx:s=>[...B.map(f=>f(s)),lc(s)]},
 a4:{a:1/4,lim:30,ctx:s=>[...B.map(f=>f(s)),lc(s)]},
};
const ks=(process.argv[3]||Object.keys(V).join()).split(',');
for(const k of ks)console.log(k,run(T,V[k]).bytes.toFixed(1));
