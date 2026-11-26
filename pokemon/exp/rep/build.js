// usage: node build.js tmpl.js out.js
// Encodes the trace's (bit, p) sequence with the decoder's exact range-coder arithmetic.
// Renormalization: loop form `for(;R<TH;R*=128)...` or single-step form `R<TH&&(R*=128,...)`.
const fs=require('fs');const {trace}=require('./lib.js');
const {tmpl,bits,Q,DV,ideal7}=trace(fs.readFileSync(process.argv[2],'utf8'),process.argv[4]||'fwd');
const single=/R<\de\d&&\(R\*=128,/.test(tmpl);
const INC=/R=-~R<<7/.test(tmpl),GE=/R>\de\d\|\|/.test(tmpl),R0=INC&&!/R=1/.test(tmpl)?0:1;const lt=(R,T)=>GE?R<=T:R<T,up=R=>INC?(R+1)*128:R*128;
const FD=/F=\(\/\*DATA/.test(tmpl),PRE=FD?"(/*":"_=>/*";
const TAIL=FD?tmpl.slice(tmpl.indexOf("DATA")+4).slice(0,24):tmpl.slice(tmpl.indexOf("DATA")+4).match(/^\*\/[^;]*/)[0]+(/S=g\+0|\(g\+0\)/.test(tmpl)?"0":"");
if(/[^\x00-\x7f]/.test(TAIL))throw "non-ascii tail";
function encode(TH){
  let R=R0,L=0n,D=0;
  for(let j=0;j<Q.length;j++){
    if(single){if(R<TH){R*=128;L*=128n;D++}}else for(;lt(R,TH);R=up(R)){L*=128n;D++}
    const y=DV[j]?R/DV[j]|0:R*Q[j]|0;
    if(y<1||y>=R)return null;
    if(bits[j])R=y;else{L+=BigInt(y);R-=y}
  }
  let V,tl;
  for(tl=Math.min(TAIL.length,D);tl>=0;tl--){let tv=0n;for(const c of TAIL.slice(0,tl))tv=tv*128n+BigInt(c.charCodeAt());
    const M=128n**BigInt(tl);V=L+(((tv-L)%M)+M)%M;if(V<L+BigInt(R))break}
  const dg=[];for(let j=0;j<D;j++){dg.push(Number(V%128n));V/=128n}dg.reverse();
  return String.fromCharCode(...dg.slice(0,D-tl));
}
let payload,th;
for(th of ['9e6','8e6','7e6','6e6','5e6','4e6','3e6','2e6','1e7']){payload=encode(+th);if(payload&&!payload.includes('*/')&&!payload.endsWith('*'))break;payload=null}
if(!payload)throw 'no */-free encoding';
const prog=tmpl.replace(/R([<>])\de\d/,(m,o)=>"R"+o+th).replace('DATA',()=>payload);
fs.writeFileSync(process.argv[3],prog);
// self-check: decode payload with Q
{const S=PRE+payload+TAIL;let i=PRE.length,R=R0,X=0,bad=-1;
for(let j=0;j<Q.length;j++){if(single){if(R<+th){R*=128;X=X*128+(S.charCodeAt(i++)||0)}}else for(;lt(R,+th);R=up(R))X=X*128+(S.charCodeAt(i++)||0);const y=DV[j]?R/DV[j]|0:R*Q[j]|0;const b=X<y;R=b?y:(X-=y,R-y);if(+b!==bits[j]){bad=j;break}}
if(bad>=0)throw 'selfcheck failed at '+bad;}
console.error('ideal7',ideal7.toFixed(1),'payload',payload.length,'code',Buffer.byteLength(prog)-payload.length,'total',Buffer.byteLength(prog),'th',th);
