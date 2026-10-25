const {cost}=require('./fast2.js');const fs=require('fs');
const fe=[...fs.readFileSync(process.argv[2],'utf8').match(/T=\[\.\.\."([^"]*)"\]/)[1]].map(c=>c.charCodeAt());
const L=x=>x/Math.log2(141);const b0=L(cost(fe));console.log('base',b0.toFixed(2));
for(const o of [{dec:.9},{dec:.95},{dec:.98},{dec:.8},{inc1:4},{inc1:5},{inc1:7},{inc1:8},{inc1:9}])console.log(JSON.stringify(o),(L(cost(fe,o))-b0).toFixed(2));
