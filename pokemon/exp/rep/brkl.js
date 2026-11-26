// L cost by scan index, and cost inside subtrees containing specials
const fs=require('fs');const {trace,DEC}=require('./lib.js');
const t=fs.readFileSync(process.argv[2],'utf8');const r=trace(t,process.argv[3]||'fwd');
const traced=r.tmpl.replace(/D=K=>/,'D=K=>(KS.push(typeof K=="number"?K:-1),SS.push(s),0)||');
const bits=r.bits;const Q=[],KS=[],SS=[];
new Function("T","Q","KS","SS","console","var I=0;"+traced.replace(DEC,"(b=!!T[I++],Q.push(1/++t))"))(bits,Q,KS,SS,{log(){}});
const by={};let sp=0;Q.forEach((p,j)=>{const c=-Math.log2(bits[j]?p:1-p)/7;const k=KS[j];by[k]=(by[k]||0)+c;if(/[^a-z]/.test(SS[j]))sp+=c});
console.log(Object.entries(by).map(([k,v])=>k+':'+v.toFixed(1)).join(' '));console.log('inside special subtrees (7-bit B)',sp.toFixed(1));
