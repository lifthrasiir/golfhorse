// usage: node mk2.js data.bin out.js <enc args...>   -- assembles and verifies
const fs=require('fs'),cp=require('child_process'),path=require('path'),{build}=require('./frames');
const [bin,outp,...a]=process.argv.slice(2),f={fwd:false,k:0};
for(let j=0;j<a.length;j++){const n=a[j].slice(2);if(n=='fwd')f.fwd=true;else f[n]=+a[++j]}
const b=build(f),data=fs.readFileSync(bin);
const prog=Buffer.concat([Buffer.from(b.pre),data,Buffer.from(b.post)]);
fs.writeFileSync(outp,prog);
const r=cp.spawnSync('node',[path.join(__dirname,'../verifier.js'),path.join(__dirname,'../sigbovik.txt'),outp],{encoding:'utf8'});
console.log(`${prog.length} bytes (code ${b.code}, data ${data.length}) ${r.stderr.trim()}`);
process.exit(r.status);
