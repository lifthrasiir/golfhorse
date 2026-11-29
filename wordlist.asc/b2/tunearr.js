// coordinate descent over a per-context array S=[...] at the start of a template.
// usage: P=4 node b2/tunearr.js base.tmpl.js 'v1,v2,...' [init.json] > log   (base must start with S=[..];)
const fs=require('fs'),{execFile}=require('child_process');
const dir=__dirname+'/var/',PP=+(process.env.P||4);
const base=fs.readFileSync(process.argv[2],'utf8');const vals=process.argv[3].split(',');
const m=base.match(/^S=\[([^\]]*)\];/);let cur=process.argv[4]?JSON.parse(fs.readFileSync(process.argv[4])):m[1].split(',');
const mk=a=>base.replace(/^S=\[[^\]]*\];/,'S=['+a.join(',')+'];');
const cf=dir+'cache-arr.json';const cache={};try{Object.assign(cache,JSON.parse(fs.readFileSync(cf)))}catch(e){}
const run=a=>new Promise(res=>{const t=mk(a);if(cache[t])return res(cache[t]);
 const f=dir+'ta'+Math.random().toString(36).slice(2)+'.tmpl.js';fs.writeFileSync(f,t);
 execFile('node',['--max-old-space-size=6000',__dirname+'/lib.js',f],(e,so)=>{fs.unlinkSync(f);const r=/ideal144 (\d+)/.exec(so);const v=r?+r[1]:1e9;cache[t]=v;fs.writeFileSync(cf,JSON.stringify(cache));res(v)})});
(async()=>{let best=await run(cur);console.log('start',cur.join(','),best);
 for(let imp=true;imp;){imp=false;
  const jobs=[];for(let k=0;k<cur.length;k++)for(const v of vals)if(v!==cur[k])jobs.push([k,v]);
  // evaluate all single changes from cur (in batches), then apply best per coordinate greedily in one go
  const res=[];for(let i=0;i<jobs.length;i+=PP){const b=jobs.slice(i,i+PP);const r=await Promise.all(b.map(([k,v])=>{const a=[...cur];a[k]=v;return run(a)}));
   b.forEach(([k,v],j)=>{res.push([k,v,r[j]]);console.log(' ',k,v,r[j],r[j]-best)})}
  const bestPer={};for(const [k,v,r] of res)if(r<best&&(!bestPer[k]||r<bestPer[k][1]))bestPer[k]=[v,r];
  const ks=Object.keys(bestPer).sort((a,b)=>bestPer[a][1]-bestPer[b][1]);
  // apply all improving changes combined, verify; fall back to the single best
  if(ks.length){const a=[...cur];ks.forEach(k=>a[k]=bestPer[k][0]);const r=await run(a);console.log('combined',ks.length,r);
   if(r<best){cur=a;best=r;imp=true}else{const k=ks[0];cur[k]=bestPer[k][0];best=bestPer[k][1];imp=true}
   console.log('IMP',cur.join(','),best);if(process.env.OUT)fs.writeFileSync(process.env.OUT,mk(cur))}}
 console.log('final',cur.join(','),best)})();
