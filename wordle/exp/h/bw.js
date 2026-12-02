const {parentPort}=require('worker_threads');const {build}=require(__dirname+'/../../build/build.js');
const Ts=[4e6,5e6,6e6,7e6,8e6,9e6,1e7,3e6,2e6];
parentPort.on('message',src=>{let r=null;try{r=build(src,{Ts});}catch(e){r={err:String(e)}}parentPort.postMessage(r&&{prog:r.prog,total:r.total,ideal:r.ideal,th:r.th,err:r.err});});
