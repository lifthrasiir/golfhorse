const fs=require('fs'),b6=require('../../build/build6.js');
const t=fs.readFileSync('../../entry.tmpl.js','utf8');
const P=b6.parse(t),D=b6.dump(P);const r=b6.optimizeLevels(P,D,{});
const W={};D.keys.forEach((k,i)=>W[k]=P.levels[r.q[i]]);
global.WT=m=>W[m+''];
const ev=require('./evfix.js');
console.log(ev.score(t.replace('(F[m=[D/0,j,v<$,!v[j]]]=F[m]||.6-(X-(X%=R/=8))/R/7)','WT([D/0,j,v<$,!v[j]])')), r.qc);
