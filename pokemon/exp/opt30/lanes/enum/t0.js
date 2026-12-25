const L=require('./lib');const T=require('fs').readFileSync('entry.tmpl.js','utf8');const al=T.match(/"([^"]{35})"/)[1];
let t=Date.now();const D=L.rows(al);const base=['0','2','~y','A-20','1','-y','3'];const cs=base.map(j=>L.ctx(D,j));console.log(D.n,Date.now()-t,'ms');
const S=L.mkS();for(const W of['t*=(p/q)**(k**.2-.8)','t*=Math.exp(Math.log(p/q)*KW[k])'])for(let i=0;i<4;i++){const f=L.comp({W});t=process.hrtime.bigint();const r=f(D,cs,1e9,S);console.log(r,Number(process.hrtime.bigint()-t)/1e6)}
