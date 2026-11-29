// helper-order greedy search: node hs.js in.js out.js lo hi  (lines [lo,hi) movable, 0-based)
const fs=require('fs'),{Worker,isMainThread,parentPort,workerData}=require('worker_threads');
const O='/Users/senokay/Works/git/golfhorse/oeis/';
if(!isMainThread){const {trace}=require(O+'build/lib3.js');const T=fs.readFileSync(process.env.TMPL||O+'entry.tmpl.js','utf8');
 parentPort.on('message',({id,src})=>parentPort.postMessage({id,c:trace(T,src).ideal/Math.log2(141)}));return}
const [,,inf,outf,lo,hi]=process.argv;let L=fs.readFileSync(inf,'utf8').split('\n');
const ok=L=>{const s=L.slice(0,+hi);const i=s.findIndex(l=>l.startsWith('I='));const need=['R=','D=','P='];if(!L[0].startsWith('R='))return false;return need.every(p=>s.findIndex(l=>l.startsWith(p))<i)};
const W=[...Array(4)].map(()=>new Worker(__filename));let id=0;const pend={};
W.forEach(w=>w.on('message',m=>{pend[m.id](m.c);delete pend[m.id]}));let rr=0;
const cost=src=>new Promise(r=>{const i=id++;pend[i]=r;W[rr++%4].postMessage({id:i,src})});
(async()=>{let best=await cost(L.join('\n'));console.log('base',best.toFixed(1));
 let imp=true;while(imp){imp=false;
  for(let i=+lo;i<+hi;i++){const cands=[];for(let j=+lo;j<+hi;j++){if(j==i)continue;const M=[...L];const [x]=M.splice(i,1);M.splice(j,0,x);if(ok(M))cands.push(M)}
   const cs=await Promise.all(cands.map(M=>cost(M.join('\n'))));let bi=-1;cs.forEach((c,k)=>{if(c<best-0.05){best=c;bi=k}});
   if(bi>=0){L=cands[bi];imp=true;console.log('move',i,best.toFixed(1));fs.writeFileSync(outf,L.join('\n'))}}}
 console.log('final',best.toFixed(1));process.exit(0)})();
