// usage: node build/build2.js tmpl.js prog.js out.js — build.js, then RegPack the decoder after the `g=_=>/*DATA*/0;` prefix.
const fs=require('fs'),cp=require('child_process');const {pack}=require('./pack.js');
const [,,T,P,O]=process.argv;
const r=cp.spawnSync('node',[__dirname+'/build.js',T,P,O],{encoding:'utf8'});if(r.status)throw r.stderr;
const e=fs.readFileSync(O,'latin1');const k=e.indexOf('*/0;')+4;const code=e.slice(k);
let pk;const W=code.match(/^with\(Math\)\{(.*)\}$/s);
if(W){const r=pack(W[1]);pk=r===W[1]?code:r.replace(/eval\((\w)\)$/,'with(Math)eval($1)')}else pk=pack(code);fs.writeFileSync(O,Buffer.from(e.slice(0,k)+pk,'latin1'));
console.error(r.stderr.trim(),'| packed code',code.length,'->',pk.length,'total',k+pk.length);
