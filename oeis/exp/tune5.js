const {run,O,LN}=require('./cm2.js');const T=require('fs').readFileSync(process.argv[2]||__dirname+'/../src/p2.js','utf8');
const B=[0,1,2,3,4,5].map(O);const lc=s=>LN(s).slice(0,2)+'|'+O(1)(s);
const word=s=>s.match(/\w*$/)[0];
const P=(s,c)=>[c,'P'+O(1)(s)];
const V={
 sP_a4:{a:1/4,lim:30,ctx:s=>[...B.map(f=>f(s)),lc(s)],sel:P,nsel:2},
 sP_a5:{a:1/5,lim:30,ctx:s=>[...B.map(f=>f(s)),lc(s)],sel:P,nsel:2},
 sP_a4w:{a:1/4,lim:30,ctx:s=>[...B.map(f=>f(s)),lc(s),word(s)],sel:P,nsel:2},
 sP_a4_l20:{a:1/4,lim:20,ctx:s=>[...B.map(f=>f(s)),lc(s)],sel:P,nsel:2},
 sP_a4_l45:{a:1/4,lim:45,ctx:s=>[...B.map(f=>f(s)),lc(s)],sel:P,nsel:2},
 sPc_a4:{a:1/4,lim:30,ctx:s=>[...B.map(f=>f(s)),lc(s)],sel:(s,c)=>[c,'P'+O(1)(s)+c],nsel:2},
 sP1_a4:{a:1/4,lim:30,ctx:s=>[...B.map(f=>f(s)),lc(s)],sel:(s,c)=>['P'+O(1)(s)+c]},
 sPL_a4:{a:1/4,lim:30,ctx:s=>[...B.map(f=>f(s)),lc(s)],sel:(s,c)=>[c,'P'+O(1)(s),'L'+LN(s).slice(0,1)+c],nsel:3},
};
const ks=(process.argv[3]||Object.keys(V).join()).split(',');
for(const k of ks)console.log(k,run(T,V[k]).bytes.toFixed(1));
