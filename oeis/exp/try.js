// usage: node exp/try.js prog.js variants.json [tmpl]  — variants: [[label,[[old,new],...]],...]
// Evaluates each variant independently (check + real build) in parallel; prints delta vs base.
const fs=require('fs'),cp=require('child_process'),os=require('os');
const [,,prog,vf,tmpl='entry.tmpl.js']=process.argv;const P=fs.readFileSync(prog,'utf8');
const V=JSON.parse(fs.readFileSync(vf,'utf8'));
const dir=fs.mkdtempSync('/private/tmp/claude-501/-Users-senokay-Works-git-golfhorse/8931e78c-133f-42b2-a3de-4376fd1eb7ac/scratchpad/try');
function ev(src,tag){const f=dir+'/'+tag+'.js';fs.writeFileSync(f,src);
 return new Promise(res=>cp.exec(`node exp/check.js ${f} | tail -1 && node build/build.js ${tmpl} ${f} /dev/null`,{maxBuffer:1e8},(e,o,se)=>{
  const ok=/ok 176\/176/.test(o)&&!/COMPAT/.test(o);const m=se.match(/total (\d+)/);res({ok,total:m?+m[1]:null,err:ok?'':(o+se).slice(-300)})}))}
(async()=>{
 const base=await ev(P,'base');console.log('base',base.total);
 const jobs=V.map(([lab,reps],i)=>async()=>{let q=P;for(const [a,b] of reps){if(q.split(a).length!==2){return console.log(lab,'PATTERN COUNT',q.split(a).length-1,JSON.stringify(a).slice(0,60))}q=q.replace(a,()=>b)}
   const r=await ev(q,'v'+i);console.log(lab.padEnd(20),r.ok?(r.total-base.total):'FAIL '+r.err.replace(/\n/g,' | ').slice(0,200))});
 let k=0;const N=Math.min(8,os.cpus().length);await Promise.all([...Array(N)].map(async()=>{while(k<jobs.length)await jobs[k++]()}));
 fs.rmSync(dir,{recursive:true});
})();
