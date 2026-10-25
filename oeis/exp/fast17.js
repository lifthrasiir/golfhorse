// fast.js proxy with the v17 contexts (word, class-8) added. cost(text) -> approx payload chars.
const F=require('./fast.js');const _A=s=>s.replace(/\w/g,c=>1/c?0:'a');
const X=[...F.DEF.extra,p=>p.match(/\w*$/)[0],p=>_A(p.slice(-8))];
const cost=T=>F.cost(T,{extra:X,w0:.12});
module.exports={cost};
if(require.main===module){const fs=require('fs');for(const f of process.argv.slice(2)){const t=Date.now();console.log(f,cost(fs.readFileSync(f,'utf8')).toFixed(1),Date.now()-t,'ms')}}
