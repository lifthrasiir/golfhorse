const {run}=require('./sim.js');
const base=require('fs').readFileSync('base.js','utf8');
// E(j,v): cell weight at current node; L=A.length-1
function test(name, expr){
  let t=base.split('[z,z/3]').join(`[q=${expr},q/3,j,v]`).split('c[+b]+=z').join(`(j=c[2],v=c[3],c[+b]+=${expr})`);
  t='var q,L;'+t.replace('F=D=>','F=D=>(L=A.length-1)&&0||');
  const r=run(t);console.log(name,'q',r.qc.toFixed(2),'data',(r.qc+r.side).toFixed(2));
}
for(const s of process.argv.slice(2)) test(s,s);
