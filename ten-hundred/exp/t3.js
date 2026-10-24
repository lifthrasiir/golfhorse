const {make}=require('./model.js');
const vc=s=>s.replace(/[aeiouy]/g,'1').replace(/[^1]/g,'0');
const ctx=(s,K)=>[K,1+s.slice(-1)+K,2+s.slice(-2)+K,3+s.slice(-3)+K,'d'+Math.min(s.length,3)+K,'v'+vc(s.slice(-4))+K];
for(const ord of ['abcdefghijklmnopqrstuvwxyz','eaiouybcdfghjklmnpqrstvwxz','etaoinshrdlucmfwypvbgkjqxz'])
for(const [n,bis] of [['unary',null],['half',(l,h)=>(l+h)>>1],['q1',(l,h)=>l+((h-l)>>2)],['first',(l,h)=>l]]){
 make({ctx,bis,ord})();console.log(ord.slice(0,5),n,Object.values(ACC).reduce((a,b)=>a+b).toFixed(1),'L',ACC.L.toFixed(0));globalThis.ACC={}}
