const {trace}=require('./lib.js');
function evalT(t){return trace(t)}
module.exports={evalT};
if(require.main===module){const r=evalT(require('fs').readFileSync(process.argv[2],'utf8'));console.log(r.ideal7.toFixed(1),r.code,r.total.toFixed(1))}
