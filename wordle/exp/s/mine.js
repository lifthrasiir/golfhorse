const fs=require('fs');const {trace}=require(__dirname+'/../../build/lib.js');
const tm=process.argv[2]||__dirname+'/../../entry.tmpl.js';
const r=trace(fs.readFileSync(tm,'utf8'));const Y=r.tmpl.match(/Y="([a-z]{26})"/)[1];
const W=fs.readFileSync(__dirname+'/../../wordle.txt','utf8').trim().split('\n');const pre=new Set();W.forEach(w=>{for(let n=1;n<=5;n++)pre.add(w.slice(0,n))});
const node={};let i=0;(function rec(s){const nd=node[s]={b:0,d:s.length,k:0};for(const c of Y){const b=pre.has(s+c)?1:0;let p=r.div?1/r.Q[i]:r.Q[i];i++;nd.b+=-Math.log2(b?p:1-p);if(b){nd.k++;if(s.length<4)rec(s+c)}}})('');
console.log('ideal bytes',(r.ideal/8).toFixed(1),'b144',(r.ideal/Math.log2(144)).toFixed(1),'code',r.code);
const agg={};for(const k in node){const t=node[k];const a=agg[t.d]||(agg[t.d]={b:0,n:0});a.b+=t.b;a.n++}
for(const k in agg)console.log('depth',k,'nodes',agg[k].n,'B',(agg[k].b/8).toFixed(1));
fs.writeFileSync(process.argv[3]||'my_nodes.json',JSON.stringify(node));
