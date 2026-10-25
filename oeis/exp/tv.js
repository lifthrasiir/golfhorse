// usage: node exp/tv.js prog.js variants.js [base.tmpl] — template variants: module.exports=[[label,[[old,new],...]],...]
// Builds each (packed, build2) two at a time; prints payload/code/total deltas.
const fs=require('fs'),cp=require('child_process'),path=require('path');
const [,,prog,vf,tb=__dirname+'/../entry.tmpl.js']=process.argv;const B=fs.readFileSync(tb,'utf8');
const V=require(path.resolve(vf));const SP='/private/tmp/claude-501/-Users-senokay-Works-git-golfhorse/08e88342-83b1-4419-a979-508216299d23/scratchpad/tv'+process.pid;fs.mkdirSync(SP,{recursive:true});
const run=(t,tag)=>new Promise(res=>{const f=SP+'/'+tag+'.tmpl.js';fs.writeFileSync(f,t);cp.execFile('node',[__dirname+'/../build/build2.js',f,prog,SP+'/'+tag+'.out.js'],{encoding:'utf8'},(e,o,se)=>{const m=se.match(/payload (\d+).*-> (\d+) total (\d+)/);res(m?{p:+m[1],c:+m[2],t:+m[3]}:{err:se.slice(-200)})})});
(async()=>{const base=await run(B,'base');console.log('base',JSON.stringify(base));
 const J=V.map(([lab,reps],i)=>async()=>{let q=B;for(const [a,b] of reps){if(q.split(a).length!==2)return console.log(lab,'PATTERN',q.split(a).length-1,a);q=q.replace(a,()=>b)}
  const r=await run(q,'v'+i);console.log(lab.padEnd(24),r.err?'ERR '+r.err.replace(/\n/g,' '):`pay ${r.p-base.p} code ${r.c-base.c} total ${r.t-base.t} (${r.t})`)});
 let k=0;await Promise.all([...Array(+process.env.J||2)].map(async()=>{while(k<J.length)await J[k++]()}));fs.rmSync(SP,{recursive:true})})();
