// parametric model via hooks. H(opts) -> data bytes
const fs=require('fs');const {trace}=require('./lib2.js');
const T=fs.readFileSync(__dirname+'/hook.tmpl.js','utf8');
const kind=K=>K[0]==='E'?0:typeof K=='number'?2:1;
function H(o={}){
  const g=globalThis;
  g.__O=o.O||(L=>[0,1,2,3,-L,~L]);
  g.__C=o.C||((j,s,L,K)=>j+s.slice(L-j)+K);
  g.__P=o.P||((J,K)=>{const r=[1,1];r.J=J;r.k=kind(K);return r});
  if(o.P){const P=o.P;g.__P=(J,K,L)=>{const r=P(J,kind(K),L,K);r.J=J;r.k=kind(K);return r}}
  g.__I=o.I||(()=>4); if(o.I){const I=o.I;g.__I=(c,b)=>I(c.J,c.k,b,c)}
  g.__M=o.M||((K,L,j)=>[K[0],L>5||L,j]);
  g.__W=o.W||(()=>.2);
  g.__LR=o.LR||(()=>1/99);
  g.__KM=o.KM||((e,l)=>[e,l>>3]);
  g.__KL=o.KL||(l=>l);
  return trace(T).ideal7;
}
module.exports={H,kind};
if(require.main===module)console.log(H());
