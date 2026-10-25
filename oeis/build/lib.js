// Runs a decoder template in trace mode: the true bits of the program text in, probabilities out.
// The template holds LEN (decoded length - 1, so that s[LEN]==X stops after the last char) and DATA.
const DEC=/R=\(b=X<\(y=R\*p(?:\|0(?:\|\|1)?|\|1)\)\)\?y:\(X-=y,R-y\)/;
const RN=/R<\de\d&&\((?:R\*=128|R<<=7),X=X<<7\|\(g\+0\)\.charCodeAt\(i\+\+\)\),?|for\(([^;]*);R<\de\d;(?:R\*=128|R<<=7)\)X=X<<7\|\(g\+0\)\.charCodeAt\(i\+\+\);/;
function bitsOf(P){const T=[];for(const ch of P){const v=ch.charCodeAt();if(v>127)throw 'non-ascii';for(let k=6;k>=0;k--)T.push(v>>k&1)}return T}
function trace(tmpl,P){
  tmpl=tmpl.replace(/\n$/,'');
  if(!DEC.test(tmpl)||!RN.test(tmpl))throw 'pattern not found';
  const bits=bitsOf(P),Q=[];
  const traced=tmpl.replace(DEC,'(b=!!T[I++],Q.push(p),b)').replace(RN,(m,a)=>a?a+';':'').replace('(0,eval)','eval').replace(/eval\(s\)(\}?)$/,'OUT(s)$1').replace(/LEN/g,P.length-1);
  let got;new Function('T','Q','OUT',"var I=0;"+traced)(bits,Q,s=>got=s);
  if(got!==P||Q.length!==bits.length)throw 'trace mismatch '+(got&&got.length)+' '+Q.length+'/'+bits.length;
  let ideal=0;Q.forEach((p,j)=>ideal-=Math.log2(bits[j]?p:1-p));
  return {tmpl,bits,Q,ideal7:ideal/7};
}
module.exports={trace,DEC,RN,bitsOf};
