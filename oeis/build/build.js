// usage: node build/build.js tmpl.js prog.js out.js
// Encodes the trace's (bit, p) sequence with the decoder's exact range-coder arithmetic (single-step renorm).
const fs=require('fs');const {trace}=require('./lib.js');
const P=fs.readFileSync(process.argv[3],'utf8');
const {tmpl,bits,Q,ideal7}=trace(fs.readFileSync(process.argv[2],'utf8'),P);
const TAIL=tmpl.slice(tmpl.indexOf('DATA')+4).match(/^\*\/[^;]*/)[0]+'0';
const loop=/for\([^;]*;R<\de\d;/.test(tmpl)||/Math\.log\([^;]*,R<\de\d&&/.test(tmpl),floor1=/R\*p\|0\|\|1/.test(tmpl),or1=/R\*p\|1\)/.test(tmpl);
function encode(TH){
  let R=1,L=0n,D=0;
  for(let j=0;j<Q.length;j++){
    if(loop)for(;R<TH;R*=128){L*=128n;D++}else if(R<TH){R*=128;L*=128n;D++}
    const y=or1?R*Q[j]|1:R*Q[j]|0||(floor1?1:0);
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
const prog=tmpl.replace(/R<\de\d/,'R<'+th).replace(/LEN/g,P.length-1).replace('DATA',()=>payload);
fs.writeFileSync(process.argv[4],prog);
// self-check: decode payload with Q
{const S='_=>/*'+payload+TAIL;let i=5,R=1,X=0,bad=-1;
for(let j=0;j<Q.length;j++){if(loop)for(;R<+th;R*=128)X=X*128+(S.charCodeAt(i++)||0);else if(R<+th){R*=128;X=X*128+(S.charCodeAt(i++)||0)}const y=or1?R*Q[j]|1:R*Q[j]|0||(floor1?1:0);const b=X<y;R=b?y:(X-=y,R-y);if(+b!==bits[j]){bad=j;break}}
if(bad>=0)throw 'selfcheck failed at '+bad;}
console.error('ideal7',ideal7.toFixed(1),'payload',payload.length,'code',Buffer.byteLength(prog)-payload.length,'total',Buffer.byteLength(prog),'th',th);
