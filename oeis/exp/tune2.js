const {run}=require('./cm.js');const T=require('fs').readFileSync(process.argv[2]||__dirname+'/../src/p2.js','utf8');
const sl=(s,i,j)=>s.slice(Math.max(0,i-j),i);
const word=(s,i)=>{let k=i;while(k>0&&/\w/.test(s[k-1]))k--;return s.slice(k,i)};
const ls=(s,i)=>s.lastIndexOf('\n',i-1)+1;
const line=(s,i,n)=>{const k=ls(s,i);return s.slice(k,Math.min(k+n,i))};
const O=[0,1,2,3,4,5].map(j=>(s,i)=>j+sl(s,i,j));
const mk=(...f)=>({ctx:(s,i)=>f.map((g,j)=>j+'/'+g(s,i))});
const V={
 l2c1:mk(...O,(s,i)=>line(s,i,2)+'|'+sl(s,i,1)),
 l2c2:mk(...O,(s,i)=>line(s,i,2)+'|'+sl(s,i,2)),
 l3c1:mk(...O,(s,i)=>line(s,i,3)+'|'+sl(s,i,1)),
 l2c1w:mk(...O,(s,i)=>line(s,i,2)+'|'+sl(s,i,1),(s,i)=>word(s,i)),
 l2c1_l1c3:mk(...O,(s,i)=>line(s,i,2)+'|'+sl(s,i,1),(s,i)=>line(s,i,1)+'|'+sl(s,i,3)),
 l2c1lim30:{...mk(...O,(s,i)=>line(s,i,2)+'|'+sl(s,i,1)),lim:30},
 l2c1lim20:{...mk(...O,(s,i)=>line(s,i,2)+'|'+sl(s,i,1)),lim:20},
 l2c1lim40:{...mk(...O,(s,i)=>line(s,i,2)+'|'+sl(s,i,1)),lim:40},
};
for(const k of (process.argv[3]||Object.keys(V).join()).split(','))console.log(k,run(T,V[k]).bytes.toFixed(1));
