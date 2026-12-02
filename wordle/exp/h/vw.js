// worker: {src, w0s:[..], lrs:[..]} -> hits [[w0,lr,v]]
const {parentPort}=require('worker_threads');const {tv}=require('./tv.js');
const lo=63/144+58/144**2, hi=lo+1/144**2;
parentPort.on('message',({src,w0s,lrs,tag})=>{const h=[];for(const w of w0s)for(const l of lrs){const v=tv(src.replace(/\|\|j\/\d+\)/,'||j/'+w+')').replace(/\)\/\d+,e\+=\+b/,')/'+l+',e+=+b'));if(v>lo-1e-6&&v<hi+1e-6)h.push([w,l,v]);}parentPort.postMessage({tag,h});});
