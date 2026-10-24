// usage: node build.js dec.tmpl.js out.js
const fs=require('fs');
const {make}=require('../exp/model.js');
const tmpl=fs.readFileSync(process.argv[2],'utf8').replace(/\n$/,'');
const ORD=tmpl.match(/O='([a-z]{26})'/)[1];
// 1. truth bits via reference DFS structure
const bits=[];make({ord:ORD,efirst:1,bis:(l,h)=>l})((b,p)=>bits.push(b));
// 2. trace: replace decode step
const DEC=/R=\(b=X<\(y=R\*p\|0\)\)\?y:\(X-=y,R-y\)/;
if(!DEC.test(tmpl))throw 'decode step not found';
const RN=/for\(;R<1<<24;R\*=128\)X=X\*128\+S\.charCodeAt\(i\+\+\);/;
if(!RN.test(tmpl))throw 'renorm not found';
const traced=tmpl.replace(DEC,'b=T[I++];Q.push(p)').replace(RN,'');
const out=[],Q=[];
new Function('T','Q','console',"var I=0;"+traced)(bits,Q,{log:s=>out.push(s)});
const W=fs.readFileSync(__dirname+'/../ten-hundred.txt','utf8').split('\n').filter(x=>x);
if(out.length!==W.length||new Set(out).size!==W.length||!out.every(w=>W.includes(w)))throw 'trace output mismatch '+out.length;
let ideal=0;Q.forEach((p,j)=>ideal-=Math.log2(bits[j]?p:1-p));
// 3. range encode (mirror decoder exactly)
const TAIL=tmpl.slice(tmpl.indexOf('DATA')+4,tmpl.indexOf("'")).match(/^[^']*?\*\/[^;]*/)[0]; // chars of g source after data
const R0=+tmpl.match(/;R=(\d+);/)[1];
function encode(R0){
let R=R0,L=0n,D=0;
for(let j=0;j<Q.length;j++){
  for(;R<1<<24;R*=128){L*=128n;D++}
  const p=Q[j],y=R*p|0;
  if(y<1||y>=R)throw 'degenerate p at '+j;
  if(bits[j])R=y;else{L+=BigInt(y);R-=y}
}
// choose V in [L,L+R) whose last tail digits match TAIL
let V,tl;
for(tl=Math.min(TAIL.length,D);tl>=0;tl--){let tv=0n;for(const c of TAIL.slice(0,tl))tv=tv*128n+BigInt(c.charCodeAt());
 const M=128n**BigInt(tl);V=L+(((tv-L)%M)+M)%M;if(V<L+BigInt(R))break}
const dg=[];for(let j=0;j<D;j++){dg.push(Number(V%128n));V/=128n}dg.reverse();
const tailDigits=tl;
return String.fromCharCode(...dg.slice(0,D-tailDigits));
}
let payload,r0;console.error('Q0',Q[0],bits.slice(0,5));
for(r0=1;r0<8;r0++){payload=encode(r0);if(!payload.includes('*/')&&!payload.endsWith('*'))break}
if(r0==8)throw 'no */-free encoding';
const prog=tmpl.replace(/;R=\d+;/,';R='+r0+';').replace('DATA',()=>payload);
fs.writeFileSync(process.argv[3],prog);
console.error('bits',bits.length,'ideal bytes7',(ideal/7).toFixed(1),'payload',payload.length,'code',prog.length-payload.length,'total',Buffer.byteLength(prog));
// self-check: decode payload with Q
{const S='_=>/*'+payload+TAIL;let i=5,R=r0,X=0,bad=-1;
for(let j=0;j<Q.length;j++){for(;R<1<<24;R*=128)X=X*128+S.charCodeAt(i++);const y=R*Q[j]|0;const b=X<y;R=b?y:(X-=y,R-y);if(+b!==bits[j]){bad=j;console.error(j,X,y,R,Q[j],bits[j],[...S.slice(5,12)].map(c=>c.charCodeAt()));break}}
console.error('selfcheck',bad,i,S.length);}
