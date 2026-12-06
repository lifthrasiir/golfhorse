const fs=require('fs'),b6=require('../../build/build6.js');
const t=fs.readFileSync(process.argv[2]||'../../entry.tmpl.js','utf8');
const P=b6.parse(t),D=b6.dump(P);const r=b6.optimizeLevels(P,D,{});
const use=new Array(D.keys.length).fill(0);for(const k of D.kseq)use[k]++;
console.log('cont',r.cont.toFixed(2),'q',r.qc.toFixed(2));
D.keys.map((k,i)=>[k,r.w[i],P.levels[r.q[i]],use[i]]).sort().forEach(x=>console.log(x[0].padEnd(22),x[1].toFixed(3),x[2].toFixed(3),x[3]));
