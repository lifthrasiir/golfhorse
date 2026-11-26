// usage: node b3/tv.js prog.js variants.js base.tmpl — variants: module.exports=[[label,[[old,new],...]],...]; J= parallelism.
// Builds each with build/build3.js; prints payload/code/total deltas.
const fs=require('fs'),cp=require('child_process'),path=require('path');
const [,,prog,vf,tb]=process.argv;const B=fs.readFileSync(tb,'utf8').replace(/\n$/,'');
const V=require(path.resolve(vf));const SP='/private/tmp/claude-501/-Users-senokay-Works-git-golfhorse/70061b35-7384-4c3f-8a5b-bdf5f3056100/scratchpad/tv'+process.pid;fs.mkdirSync(SP,{recursive:true});
const run=(t,tag)=>new Promise(res=>{const f=SP+'/'+tag+'.tmpl.js';fs.writeFileSync(f,t);cp.execFile('node',[__dirname+'/../build/build3.js',f,prog,SP+'/'+tag+'.out.js'],{encoding:'utf8'},(e,o,se)=>{const m=se.match(/ideal ([\d.]+) payload (\d+).*-> (\d+) total (\d+)/);res(m?{i:+m[1],p:+m[2],c:+m[3],t:+m[4]}:{err:se.slice(-300)})})});
(async()=>{const base=await run(B,'base');console.log('base',JSON.stringify(base));
 const J=V.map(([lab,reps],i)=>async()=>{let q=B;for(const [a,b] of reps){if(q.split(a).length!==2)return console.log(lab,'PATTERN',q.split(a).length-1,a);q=q.replace(a,()=>b)}
  const r=await run(q,'v'+i);console.log(lab.padEnd(28),r.err?'ERR '+r.err.replace(/\n/g,' '):`ideal ${(r.i-base.i).toFixed(1)} pay ${r.p-base.p} code ${r.c-base.c} total ${r.t-base.t} (${r.t})`)});
 let k=0;await Promise.all([...Array(+process.env.J||8)].map(async()=>{while(k<J.length)await J[k++]()}));fs.rmSync(SP,{recursive:true})})();
