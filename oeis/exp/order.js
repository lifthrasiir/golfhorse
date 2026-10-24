// try orderings of the stored-data block
const fs=require('fs');const {run}=require('./cm4.js');const {O,LN}=require('./cm2.js');
const P=fs.readFileSync(process.argv[2],'utf8');
const opt={a:1/4,sel:(s,c)=>[c,'P'+O(1)(s)],nsel:2,up:(n,b)=>{n[0]*=.97;n[1]*=.97;n[b]++},ctx:s=>[...[0,1,2,3,4,5].map(j=>O(j)(s)),LN(s).slice(0,2)+'|'+O(1)(s)]};
const i=P.indexOf('console.log(`'),j=P.lastIndexOf('`)');
const head=P.slice(0,i),data=P.slice(i+13,j).split('\n'),tail=P.slice(j+2);
const ords={asis:data,lex:[...data].sort(),len:[...data].sort((a,b)=>a.length-b.length),
 terms:[...data].sort((a,b)=>a.split(',').length-b.split(',').length),
 maxdig:[...data].sort((a,b)=>Math.max(...a.split(',').map(x=>x.length))-Math.max(...b.split(',').map(x=>x.length))),
 rev:[...data].reverse()};
for(const k in ords){const q=head+'console.log(`'+ords[k].join('\n')+'`)'+tail;console.log(k,run(q,opt).bytes.toFixed(1))}
const q2='console.log(`'+data.join('\n')+'`)\n'+head+tail.replace(/^\n/,'');console.log('front',run(q2,opt).bytes.toFixed(1));
