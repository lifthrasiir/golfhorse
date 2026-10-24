// Local search over letter classes. node cls.js K feats [init groups]
const { Worker, isMainThread, parentPort, workerData } = require('worker_threads');
const AL='abcdefghijklmnopqrstuvwxyz';
if (isMainThread) {
  const [K,feats,init='aeiouy']=process.argv.slice(2);
  const ws=Array.from({length:9},()=>new Worker(__filename,{workerData:{feats}}));
  const evalAll=cands=>new Promise(res=>{const out=[];let q=0;const nx=w=>{if(q<cands.length)w.postMessage(cands[q++])};
    ws.forEach(w=>{w.removeAllListeners('message');w.on('message',r=>{out.push(r);if(out.length==cands.length)res(out);else nx(w)});nx(w)})});
  // assignment: letter -> class 0..K-1 ; class K-1 is the default 'c'
  let asg={};for(const c of AL)asg[c]=+K-1;init.split(',').forEach((g,i)=>{for(const c of g)asg[c]=i});
  const str=a=>Array.from({length:+K-1},(_,i)=>AL.split('').filter(c=>a[c]==i).join('')).join(',');
  (async()=>{
    let [best]=await evalAll([str(asg)]);console.log('start',(best.bits/7).toFixed(1),best.cls);
    for(let it=0;it<10;it++){
      const cands=[];for(const c of AL)for(let k=0;k<+K;k++)if(asg[c]!=k){const a={...asg,[c]:k};cands.push(str(a))}
      const r=await evalAll([...new Set(cands)]);r.sort((a,b)=>a.bits-b.bits);
      if(r[0].bits>=best.bits-1)break;best=r[0];
      asg={};for(const c of AL)asg[c]=+K-1;best.cls.split(',').forEach((g,i)=>{for(const c of g)asg[c]=i});
      console.log(it,(best.bits/7).toFixed(1),best.cls);
    }
    process.exit(0);
  })();
} else {
  const {decisions,column,cost}=require('./cm2.js');const {setClasses}=require('./cm.js');const {F,S}=require('./pool.js');
  const D=decisions([0,1,2,3,4],'esaoriltnudycpmhgbkfwvzjxq');
  const names=workerData.feats.split(',');const cache={};const sel=column(D,S.dk);
  parentPort.on('message',cls=>{setClasses(cls);
    const cols=names.map(n=>/^(v|x)/.test(n)?column(D,F[n]):(cache[n]||(cache[n]=column(D,F[n]))));
    parentPort.postMessage({cls,bits:cost(D,cols,sel,{a:.3})});});
}
