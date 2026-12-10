// node var.js base.js code '["from","to"]' ... -> score of a variant
const fs=require('fs'),{run}=require('./sim.js');
let t=fs.readFileSync(process.argv[2],'utf8');const code=+process.argv[3];
for(const a of process.argv.slice(4)){const[x,y]=JSON.parse(a);if(!t.includes(x))throw 'missing '+x;t=t.split(x).join(y);}
const r=run(t);console.log(`cont ${r.cont.toFixed(2)} q ${r.qc.toFixed(2)} nk ${r.nk} data ${(r.qc+r.side).toFixed(2)} TOT ${(code+r.qc+r.side).toFixed(2)}`);
