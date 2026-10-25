const {cost}=require('./fast2.js');const fs=require('fs');
const fe=[...fs.readFileSync(process.argv[2],'utf8').match(/T=\[\.\.\."([^"]*)"\]/)[1]].map(c=>c.charCodeAt());
const L=x=>x/Math.log2(141);const b0=L(cost(fe));console.log('base',b0.toFixed(2));
for(const o of [{lr:700},{lr:900},{w0:.03},{w0:.05},{pri:.3},{inc:5},{inc:7},{pri:.3,inc:8}])console.log(JSON.stringify(o),(L(cost(fe,o))-b0).toFixed(2));
