// Trace mode for base-144 templates (see README "Coding"). The renorm is a for-loop
//   for(INIT;R<TH;R*=144)h=h||((y=(g+0).charCodeAt(i++))>>11?y%57344+297361:y+17),X=X*144+--h%144,h=h/144|0;
// (or with a shorter alias of the charCodeAt call) and the decision R=(b=X<(y=R*p|1))?y:(X-=y,R-y).
const DEC=/R=\(b=X<\(y=R\*p(\|0|\|1)\)\)\?y:\(X-=y,R-y\)/;
const RN=/for\(([^;]*);R<(\d+e\d+);R\*=(14[14])\)(h=(?:h\/14[14]\|0)?\|\|.*?,X=X\*14[14]\+--h%14[14](?:,h=h\/14[14]\|0)?);/;
function bitsOf(P){const T=[];for(const ch of P){const v=ch.charCodeAt();if(v>127)throw 'non-ascii';for(let k=6;k>=0;k--)T.push(v>>k&1)}return T}
function trace(tmpl,P){
  tmpl=tmpl.replace(/\n$/,'');
  const d=tmpl.match(DEC),r=tmpl.match(RN);if(!d||!r)throw 'pattern not found';
  const bits=bitsOf(P),Q=[];
  const traced=tmpl.replace(DEC,'(b=!!T[I++],Q.push(p),b)').replace(RN,(m,a)=>a+';').replace(/eval\(s\)(\}?)$/,'OUT(s)$1').replace(/LEN/g,P.length-1);
  let got;new Function('T','Q','OUT',"var I=0;"+traced)(bits,Q,s=>got=s);
  if(got!==P||Q.length!==bits.length)throw 'trace mismatch '+(got&&got.length)+' '+Q.length+'/'+bits.length;
  let ideal=0;Q.forEach((p,j)=>ideal-=Math.log2(bits[j]?p:1-p));
  return {tmpl,bits,Q,ideal,or1:d[1]=='|1',TH:+r[2],B:+r[3]};
}
module.exports={trace,DEC,RN,bitsOf};
