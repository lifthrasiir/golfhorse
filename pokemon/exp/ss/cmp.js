const S=require('./sb.js');const fs=require('fs');const tp=fs.readFileSync(process.argv[2],'utf8');
for(const o of [{full:1,passes:8,iters:300},{full:1,passes:8,iters:300,anneal:300000},{full:1,passes:8,iters:400},{full:1,passes:8,iters:400,anneal:300000},{full:1,passes:8,iters:1000,anneal:300000}]){const r=S.evalT(tp,o);console.log(JSON.stringify(o),r.cont.toFixed(2),r.data.toFixed(2))}
