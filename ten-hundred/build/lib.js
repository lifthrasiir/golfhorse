const fs=require('fs');
const {make}=require('../exp/model.js');
const W=fs.readFileSync(process.env.LIST||__dirname+'/../ten-hundred.txt','utf8').split('\n').filter(x=>x);
const DEC=/R=\(b=X<\(y=R\*p\|0\)\)\?y:\(X-=y,R-y\)/;
const RN=/for\((\w=\w)?;R<(\de\d);R(?:\*=128|<<=7)\)X=(?:X\*128\+|X<<7\|)S\.charCodeAt\(i\+\+\);?/;
const bitsCache={};
function trace(tmpl){
  tmpl=tmpl.replace(/\n$/,'');
  const ORD=tmpl.match(/'([a-z]{26})'/)[1];
  const bits=bitsCache[ORD]||(bitsCache[ORD]=(()=>{const b=[];make({ord:ORD,efirst:1,bis:(l,h)=>l,vsplit:+process.env.VSPLIT||0})(x=>b.push(x));return b})());
  if(!DEC.test(tmpl))throw 'pattern not found';
  const traced=tmpl.replace(DEC,'(b=!!T[I++],Q.push(p))').replace(RN,(m,a)=>a?a+';':'');
  const out=[],Q=[];
  new Function('T','Q','console',"var I=0;"+traced)(bits,Q,{log:s=>out.push(s)});
  if(out.length!==W.length||new Set(out).size!==W.length||!out.every(w=>W.includes(w)))throw 'trace output mismatch '+out.length;
  let ideal=0;Q.forEach((p,j)=>ideal-=Math.log2(bits[j]?p:1-p));
  return {tmpl,bits,Q,ideal7:ideal/7,code:tmpl.length-4,total:ideal/7+tmpl.length-4};
}
module.exports={trace,W,DEC,RN};
