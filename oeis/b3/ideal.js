// usage: node b3/ideal.js tmpl prog... — ideal payload bytes (base 141) per program
const fs=require('fs');const {trace}=require('../build/lib3.js');const TT=fs.readFileSync(process.argv[2],'utf8');
for(const f of process.argv.slice(3))console.log((trace(TT,fs.readFileSync(f,'utf8')).ideal/Math.log2(141)).toFixed(1),f);
