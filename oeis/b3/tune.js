// usage: node b3/tune.js tmpl.js prog.js 'v0,v1,...' 'mul|add:step,...' [rounds]
// Template holds placeholders $0,$1,...; coordinate descent on the trace ideal (bits/log2 141), J workers.
const fs=require('fs'),cp=require('child_process'),os=require('os');
if(process.argv[2]=='--worker'){const {trace}=require('../build/lib3.js');const P=fs.readFileSync(process.argv[3],'utf8');
  process.on('message',t=>{let r;try{r=trace(t,P).ideal/Math.log2(141)}catch(e){r=1e9}if(!isFinite(r))r=1e9;process.send(r)});return}
const [,,TF,PF,V0,ST,RO='3']=process.argv;const T=fs.readFileSync(TF,'utf8').replace(/\n$/,'');
let v=V0.split(',').map(Number);const st=ST.split(',').map(s=>{const [k,x]=s.split(':');return [k,+x]});
const J=+process.env.J||10;const W=[...Array(J)].map(()=>cp.fork(__filename,['--worker',PF]));const idle=[...W];const waiters=[];
const fmt=x=>+x.toPrecision(4)+'';
const inst=v=>T.replace(/\$(\d+)/g,(m,i)=>fmt(v[i]));
function ev(v){return new Promise(res=>{const go=w=>{w.once('message',r=>{res(r);idle.push(w);if(waiters.length)waiters.shift()(idle.pop())});w.send(inst(v))};idle.length?go(idle.pop()):waiters.push(go)})}
(async()=>{let best=await ev(v);console.log('start',best.toFixed(2),v.map(fmt).join());
 for(let r=0;r<+RO;r++){let imp=false;
  const cands=[];v.forEach((_,i)=>{const [k,s]=st[i]||st[0];for(const d of [-2,-1,1,2]){const w=[...v];w[i]=k=='mul'?v[i]*Math.pow(s,d):v[i]+d*s;cands.push([i,w])}});
  const rs=await Promise.all(cands.map(([i,w])=>ev(w).then(c=>[c,i,w])));
  // greedy: apply best per coordinate if improving, then re-evaluate combo
  const per={};for(const [c,i,w] of rs)if(c<best-0.05&&(!per[i]||c<per[i][0]))per[i]=[c,w[i]];
  const w=[...v];for(const i in per)w[i]=per[i][1];
  if(Object.keys(per).length){const c=await ev(w);if(c<best){best=c;v=w;imp=true}else{const [i,[c1,x]]=Object.entries(per).sort((a,b)=>a[1][0]-b[1][0])[0];if(c1<best){best=c1;v[i]=x;imp=true}}}
  console.log('round',r,best.toFixed(2),v.map(fmt).join());if(!imp)break}
 W.forEach(w=>w.kill())})();
