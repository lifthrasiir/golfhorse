// node sub.js base.tmpl.js out.tmpl.js '["from","to"]' ...
const fs=require('fs');let t=fs.readFileSync(process.argv[2],'utf8').replace(/\n$/,'');
for(const a of process.argv.slice(4)){const [x,y]=JSON.parse(a);if(!t.includes(x))throw 'missing '+x;t=t.split(x).join(y)}
fs.writeFileSync(process.argv[3],t);
