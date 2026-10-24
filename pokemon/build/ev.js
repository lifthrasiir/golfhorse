// node build/ev.js tmpl.js [sed-like replacements as JSON pairs...]; prints ideal7, code, total
const fs=require('fs');const {trace}=require('./lib.js');
let t=fs.readFileSync(process.argv[2],'utf8');
for(const a of process.argv.slice(3)){const [x,y]=JSON.parse(a);if(!t.includes(x))throw 'missing '+x;t=t.replace(x,y)}
try{const r=trace(t);console.log(r.ideal7.toFixed(1),r.code,r.total.toFixed(1))}catch(e){console.log('ERR',e+'')}
