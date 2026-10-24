const fs=require('fs');const {make}=require('../exp/model.js');
const tmpl=fs.readFileSync(process.argv[2],'utf8');const ORD=tmpl.match(/'([a-z]{26})'/)[1];
const bits=[];make({ord:ORD,efirst:1,bis:(l,h)=>l})(x=>bits.push(x));
const {DEC}=require("./lib.js");const traced=tmpl.replace(DEC,"(b=!!T[I++],Q.push([p,K]))");
const Q=[];new Function('T','Q','console',"var I=0;"+traced)(bits,Q,{log:()=>0});
const acc={};Q.forEach(([p,K,s],j)=>{const c=-Math.log2(bits[j]?p:1-p)/7;const k=K[0]=='L'?'L'+(bits[j]?'hit':'miss'):K.slice(0,6);acc[k]=(acc[k]||0)+c;});
for(const k in acc)console.log(k,acc[k].toFixed(1));
