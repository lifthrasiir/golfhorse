// Runs a decoder template in trace mode: true bits in, probabilities out.
const {W}=require('../exp/cm.js');const {bits:mk}=require('../exp/bits.js');
const DEC=/R=\(b=X<\(y=R\*p\|0\)\)\?y:\(X-=y,R-y\)/;
const RN=/for\(;R<(\de\d);R\*=128\)X=X(?:\*128\+|<<7\|)(?:S|\(g\+0\))\.charCodeAt\(i\+\+\);?|R<\de\d&&\(R\*=128,X=X(?:\*128\+|<<7\|)(?:S|\(g\+0\))\.charCodeAt\(i\+\+\)\),?/;
function trace(tmpl){
  tmpl=tmpl.replace(/\n$/,'');
  const ORD=(tmpl.match(/Y=(["'])((?:\\.|(?!\1).)*)\1/)||tmpl.match(/(")([^"]{30,})"\[/))[2].replace(/\\(.)/g,"$1");
  const bits=mk(ORD,{forceM:!/!k&&!e&&s\|\|/.test(tmpl),rootE:!/e=s&&D/.test(tmpl),lastAsk:!/c<\d\d/.test(tmpl)});
  if(!DEC.test(tmpl)||!RN.test(tmpl))throw 'pattern not found';
  const traced=tmpl.replace(DEC,'(b=!!T[I++],Q.push(p))').replace(RN,'');
  const out=[],Q=[];
  new Function('T','Q','console',"var I=0;"+traced)(bits,Q,{log:s=>out.push(s)});
  if(out.length!==W.length||new Set(out).size!==W.length||!out.every(w=>W.includes(w))||Q.length!==bits.length)throw 'trace output mismatch '+out.length+' '+Q.length+'/'+bits.length;
  let ideal=0;Q.forEach((p,j)=>ideal-=Math.log2(bits[j]?p:1-p));
  return {tmpl,bits,Q,ideal7:ideal/7,code:Buffer.byteLength(tmpl)-4,total:ideal/7+Buffer.byteLength(tmpl)-4};
}
module.exports={trace,W,DEC,RN};
