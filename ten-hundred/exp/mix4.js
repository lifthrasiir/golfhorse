const {run}=require('./mix3.js');
const L=p=>p.slice(-1),L2=p=>p.slice(-2),L3=p=>p.slice(-3),D=p=>Math.min(p.length,3);
const K=e=>e.t=='L'?e.k:e.t=='M'?Math.min(e.nc,3)+':'+e.endk:'';
const d=[e=>K(e),e=>L(e.path)+K(e),e=>L2(e.path)+K(e),e=>L3(e.path)+K(e),e=>D(e.path)+':'+K(e),e=>e.t=='L'?e.k+':'+e.nc+e.end:K(e)];
for(const dd of [0.3,0.6,1,2])for(const lim of [30,255,1e9])for(const w0 of [0.2,0.3,0.5])console.log(dd,lim,w0,run(d,{lr:0.008,d:dd,lim,w0}).toFixed(0));
