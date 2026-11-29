// node sweep.js prog tmpl out lo hi : per-line single-letter rename sweep, parallel costs then greedy accept with check
const fs=require('fs'),cp=require('child_process'),{Worker,isMainThread,parentPort,workerData}=require('worker_threads');
const O='/Users/senokay/Works/git/golfhorse/oeis/';
if(!isMainThread){const {trace}=require(O+'build/lib3.js');const T=fs.readFileSync(workerData,'utf8');
 parentPort.on('message',({id,src})=>{let c;try{c=trace(T,src).ideal/Math.log2(141)}catch(e){c=1e9}parentPort.postMessage({id,c})});return}
const [,,pf,tf,outf,lo,hi]=process.argv;let P=fs.readFileSync(pf,'utf8');
const NW=8,W=[...Array(NW)].map(()=>new Worker(__filename,{workerData:tf}));let id=0;const pend={};
W.forEach(w=>w.on('message',m=>{pend[m.id](m.c);delete pend[m.id]}));let rr=0;
const cost=src=>new Promise(r=>{const i=id++;pend[i]=r;W[rr++%NW].postMessage({id:i,src})});
const ok=s=>{fs.writeFileSync(outf+'.tmp.js',s);const o=cp.execSync(`node ${O}exp/check.js ${outf}.tmp.js | tail -3`,{cwd:O}).toString();return /ok 176\/176/.test(o)&&!/COMPAT/.test(o)};
const lets='nkdxijmtsvqeaflrcbuo';
(async()=>{const L=P.split('\n');const base=await cost(P);console.log('base',base.toFixed(2));
 const V=[];for(let i=+lo;i<+hi;i++){const l=L[i];if(P.split(l).length!==2)continue;
  const body=l.replace(/\d+n/g,'');const ids=new Set((body.match(/(?<![\w.$])[a-z](?![\w$])/g)||[]));
  for(const x of ids)for(const y of lets){if(ids.has(y))continue;const re=new RegExp('(?<![\\w.$])'+x+'(?![\\w$])','g');V.push([i+':'+x+'>'+y,l,l.replace(re,y)])}}
 console.log('variants',V.length);
 const cs=await Promise.all(V.map(([lab,a,b])=>cost(P.replace(a,()=>b)).then(c=>[c-base,lab,a,b])));
 cs.sort((a,b)=>a[0]-b[0]);const good=cs.filter(x=>x[0]<-0.05);console.log('candidates',good.length);
 let best=base;const used=new Set();
 for(const [d,lab,a,b] of good){const ln=lab.split(':')[0];if(P.split(a).length!==2)continue;
  const q=P.replace(a,()=>b);const c=await cost(q);if(c<best-0.05&&ok(q)){best=c;P=q;console.log('accept',lab,d.toFixed(2),(best-base).toFixed(2));fs.writeFileSync(outf,P)}}
 console.log('total',(best-base).toFixed(2));fs.writeFileSync(outf,P);process.exit(0)})();
