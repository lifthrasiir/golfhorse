// node s1.js state.json hits.json [noz] : base variants (a1 constant, single z steps) x (init divisor, mixer rate) grid; keeps those whose code value starts with the digits of "/*" (R=i=1), costed with ../g/fr.js
// generate base variants (a1 const K, z tweaks), find (w0,lr) window hits, cost them with fr.js
const fs=require('fs'),{Worker}=require('worker_threads');const G=__dirname+'/../../exp/g/';
const {mk}=require(G+'mkg.js');
const st=JSON.parse(fs.readFileSync(process.argv[2]));
const bases=[];
for(let K=+(process.env.KLO||240);K<=+(process.env.KHI||262);K++)bases.push({...st,opt:{...st.opt,a1e:'.9**z*'+K}});
if(!process.argv[4])for(let j=0;j<st.Z.length;j++)for(const d of[-1,1]){const Z=[...st.Z];Z[j]+=d;if([34,92,10,13].includes(Z[j])||Z[j]<0||Z[j]>127)continue;bases.push({...st,Z});}
const w0s=[];for(let w=230;w<=320;w++)w0s.push(w);const lrs=[];for(let l=54;l<=66;l++)lrs.push(l);
const NW=9;const ws=[...Array(NW)].map(()=>new Worker(__dirname+'/vw.js'));
let q=0,done=0;const hits=[];
ws.forEach(w=>{const nx=()=>{if(q>=bases.length){if(++done==NW)fin();return;}const k=q++;w.once('message',r=>{r.h.forEach(h=>hits.push({k,w0:h[0],lr:h[1],v:h[2]}));nx();});let src;try{src=mk(bases[k]);}catch(e){nx();return;}w.postMessage({src,w0s,lrs,tag:k});};nx();});
function fin(){ws.forEach(w=>w.terminate());
 process.env.WK='fr.js';const {run,end}=require(G+'pool.js');
 const jobs=hits.map(h=>({...bases[h.k],lr:h.lr,opt:{...bases[h.k].opt,w0e:'j/'+h.w0}}));
 run(jobs).then(r=>{const out=hits.map((h,i)=>({st:jobs[i],cost:r[i],v:h.v})).sort((a,b)=>a.cost-b.cost);fs.writeFileSync(process.argv[3],JSON.stringify(out));out.slice(0,30).forEach(o=>console.log(o.cost.toFixed(2),o.v,o.st.lr,o.st.opt.w0e,o.st.opt.a1e,JSON.stringify(o.st.Z)));end();});}
