// Score all 120 position orders with a generic feature set (all masks over known positions + k + vc pattern).
const { Worker, isMainThread, parentPort, workerData } = require('worker_threads');
if (isMainThread) {
  const perms=[];(function p(a,r){if(!r.length)perms.push(a.join(''));r.forEach((x,i)=>p([...a,x],r.filter((_,j)=>j!=i)))})([],[0,1,2,3,4]);
  const out=[];let q=0;
  const ws=Array.from({length:9},()=>new Worker(__filename));
  ws.forEach(w=>{const nx=()=>{if(q<perms.length)w.postMessage(perms[q++]);else w.terminate()};w.on('message',r=>{out.push(r);if(out.length==perms.length){out.sort((a,b)=>a[1]-b[1]);console.log(out.map(x=>x[0]+':'+x[1].toFixed(0)).join(' '))}nx()});nx()});
} else {
  const {decisions,column,cost}=require('./cm2.js');const {L,vc}=require('./cm.js');
  parentPort.on('message',P=>{
    const PP=[...P].map(Number),A='esaoriltnudycpmhgbkfwvzjxq';const D=decisions(PP,A);
    const fs=[];const known=m=>m.every(i=>i);
    // masks over the first 4 positions in decision order (the last is never known)
    for(let m=0;m<16;m++){const ps=PP.slice(0,4).filter((_,j)=>m>>j&1);fs.push(st=>m+ps.map(i=>L(st,i)).join('')+st.d+st.c)}
    fs.push(st=>'v'+st.w.map(vc).join('')+st.d+st.c, st=>'k'+st.d+st.c+st.k);
    const r=cost(D,fs.map(f=>column(D,f)),column(D,st=>st.d+''+Math.min(st.k,4)),{a:.3});
    parentPort.postMessage([P,r/7]);
  });
}
