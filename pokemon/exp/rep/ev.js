// node ev.js tmpl gen  -> ideal, code, total
const fs=require('fs');const {trace}=require('./lib.js');
const r=trace(fs.readFileSync(process.argv[2],'utf8'),process.argv[3]||'fwd');
console.log(process.argv[2],process.argv[3]||'fwd','data',r.ideal7.toFixed(1),'code',r.code,'total',r.total.toFixed(1));
