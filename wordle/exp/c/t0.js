process.env.Y='uoaieysbdrnltcfmphxwgkzjvq';
const {cost,D,N}=require('../b/bfs.js');
const t=require('fs').readFileSync(__dirname+'/../../entry.tmpl.js','utf8');
const F=[...t.match(/T=\[\.\.\."([^"]*)"\]/)[1]].map(c=>c.charCodeAt()).map(v=>v<243?[v,'']:[v-243,'noc']);
console.log(JSON.stringify(F));
const lv=new Float64Array(10);
console.log(cost(F,{lr:900,lv}));
for(let d=0;d<5;d++){const n1=D.filter(x=>x.s.length==d&&x.b).length,n=D.filter(x=>x.s.length==d).length;console.log(d,n,n1,(lv[d*2]/8).toFixed(0),(lv[d*2+1]/8).toFixed(0))}
