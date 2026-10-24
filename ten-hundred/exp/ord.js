const {run}=require('./mix3.js');
const L=p=>p.slice(-1),L2=p=>p.slice(-2),L3=p=>p.slice(-3),D=p=>Math.min(p.length,3);
const K=e=>e.t=='L'?e.k:e.t=='M'?Math.min(e.nc,3)+':'+e.endk:'';
const d=[e=>K(e),e=>L(e.path)+K(e),e=>L2(e.path)+K(e),e=>L3(e.path)+K(e),e=>D(e.path)+':'+K(e),e=>e.t=='L'?e.k+':'+e.nc+e.end:K(e)];
console.log(process.env.ORD,run(d,{lr:0.008,d:0.3,w0:0.2}).toFixed(1));
