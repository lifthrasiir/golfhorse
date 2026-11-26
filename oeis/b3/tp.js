// usage: node b3/tp.js prog.js variants.json [tmpl]  — variants: [[label,[[old,new],...]],...] (JSON)
// Each variant: apply exact string replacements (each `old` must occur exactly once), check correctness
// (exp/check.js: 176/176, no COMPAT), and measure the ideal payload (bytes, base 141) under the template.
// Prints delta vs the base program (negative = better). J= parallelism (default 4).
const fs=require('fs'),cp=require('child_process'),path=require('path');
const [,,prog,vf,tmpl=path.join(__dirname,'cur.tmpl.js')]=process.argv;const P=fs.readFileSync(prog,'utf8');
const V=JSON.parse(fs.readFileSync(vf,'utf8'));
const dir=fs.mkdtempSync((process.env.TMPD||'/private/tmp/claude-501/-Users-senokay-Works-git-golfhorse/70061b35-7384-4c3f-8a5b-bdf5f3056100/scratchpad')+'/tp');
const {trace}=require('../build/lib3.js');const T=fs.readFileSync(tmpl,'utf8');
const cost=src=>trace(T,src).ideal/Math.log2(141);
function ev(src,tag){const f=dir+'/'+tag+'.js';fs.writeFileSync(f,src);
 return new Promise(res=>cp.exec(`node ${__dirname}/../exp/check.js ${f} | tail -3`,{maxBuffer:1e8,cwd:path.join(__dirname,'..')},(e,o,se)=>{
  const ok=/ok 176\/176/.test(o)&&!/COMPAT/.test(o);let c=null;try{c=cost(src)}catch(x){}res({ok,c,err:ok?'':(o+se).slice(-300)})}))}
(async()=>{
 const base=await ev(P,'base');console.log('base',base.c&&base.c.toFixed(1),base.ok?'':'BASE FAILS '+base.err);
 const jobs=V.map(([lab,reps],i)=>async()=>{let q=P;for(const [a,b] of reps){if(q.split(a).length!==2){return console.log(lab,'PATTERN COUNT',q.split(a).length-1,JSON.stringify(a).slice(0,60))}q=q.replace(a,()=>b)}
   const r=await ev(q,'v'+i);console.log(lab.padEnd(24),r.ok?(r.c-base.c).toFixed(1):'FAIL '+r.err.replace(/\n/g,' | ').slice(0,200))});
 let k=0;const N=+process.env.J||4;await Promise.all([...Array(N)].map(async()=>{while(k<jobs.length)await jobs[k++]()}));
 fs.rmSync(dir,{recursive:true});
})();
