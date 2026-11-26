// cost breakdown by decision kind for the base template: tag each decision with K via instrumented D
const fs=require('fs');const {trace}=require('./lib.js');
const t=fs.readFileSync(process.argv[2],'utf8');const r=trace(t,process.argv[3]||'fwd');
// re-run with key capture
const traced=r.tmpl.replace(/D=K=>/,'D=K=>(KS.push(K[0]===undefined?(Array.isArray(K)?"M":"L"):K[0]),0)||');
const bits=r.bits;const {DEC}=require('./lib.js');const Q=[],KS=[];
new Function("T","Q","KS","console","var I=0;"+traced.replace(DEC,"(b=!!T[I++],Q.push(1/++t))"))(bits,Q,KS,{log(){}});
const acc={};Q.forEach((p,j)=>{const k=KS[j];acc[k]=acc[k]||[0,0];acc[k][0]-=Math.log2(bits[j]?p:1-p)/8;acc[k][1]++});
console.log(JSON.stringify(Object.fromEntries(Object.entries(acc).map(([k,v])=>[k,[+v[0].toFixed(1),v[1]]]))));
