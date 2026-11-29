// better level fit via pokemon's fit(); node fit2.js tmpl [ms] [out.js]
const fs=require('fs');const sb=require('../../build/sb.js');const {fit}=require('../../../pokemon/exp/or/xp.js');
const src=fs.readFileSync(process.argv[2],'utf8');const P=sb.parse(src);const D=sb.dump(P);
const LV=[...Array(P.nl)].map((_,i)=>P.lev(i));
const r0=sb.optimize(D,P,{full:1,passes:8,iters:400,pair:1});console.log('sb data',r0.data.toFixed(2));
const r=fit({rows:D.rows,keys:D.keys,bits:P.bits,wb:P.wb,LVK:D.keys.map(_=>LV)},{ms:+(process.argv[3]||20000)});
const w=Float64Array.from(D.keys,k=>LV[r.levels[k]]);console.log('fit data',sb.cost(D,P,w).toFixed(2));
