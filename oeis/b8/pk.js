// usage: node b8/pk.js tmpl.js [beam=32] [-v]  -> packed decoder size (code after the g=_=>/*DATA*/0; prefix), raw size
const fs=require('fs');const {pack}=require('../build/pack.js');
const t=fs.readFileSync(process.argv[2],'utf8').replace(/\n$/,'').replace(/LEN/g,9113);
const k=t.indexOf('*/0;')+4;const code=t.slice(k);const pc=pack(code,+(process.argv[3]||32));
console.log(pc.length,code.length);if(process.argv[4])console.log(pc);
