// node sbuild.js tmpl.js out.js  -- semi-static weights encoder
const fs=require('fs');const {evalT,RN,WR,DEC,W}=require('./sb.js');
const src=fs.readFileSync(process.argv[2],'utf8');
const r=evalT(src,{full:1,passes:8,iters:400,ckpt:[...Array(29)].map((_,i)=>100+50*i)});const P=r.P,tmpl=P.tmpl;
// exact event trace
const levExpr=tmpl.match(WR)[2];
const traced=tmpl.replace(RN,'EV.push(0)').replace(WR,'(m=WT[m],EV.push(-1-m),'+levExpr+')').replace(DEC,'(b=!!T[I++],EV.push([b,++t]))');
const EV=[],out=[];new Function('T','EV','WT','console','var I=0;'+traced)(P.bits,EV,r.levels,{log:s=>{out.push(s)}});
if(out.length!==W.length||new Set(out).size!==W.length||!out.every(w=>W.includes(w)))throw 'trace output mismatch';
const TAIL=tmpl.slice(tmpl.indexOf('DATA')+4).slice(0,24);if(/[^\x00-\x7f]/.test(TAIL))throw 'non-ascii tail';
function encode(TH){let R=1,L=0n,D=0;
  for(const e of EV){
    if(e===0){if(R<TH){R*=128;L*=128n;D++;if(R>=2**31)return null}}
    else if(typeof e=='number'){R>>=P.wb;if(R<1)return null;L+=BigInt((-1-e)*R)}
    else{const y=R/e[1]|0;if(y<1||y>=R)return null;if(e[0])R=y;else{L+=BigInt(y);R-=y}}}
  let V,tl;for(tl=Math.min(TAIL.length,D);tl>=0;tl--){let tv=0n;for(const c of TAIL.slice(0,tl))tv=tv*128n+BigInt(c.charCodeAt());
    const M=128n**BigInt(tl);V=L+(((tv-L)%M)+M)%M;if(V<L+BigInt(R))break}
  const dg=[];for(let j=0;j<D;j++){dg.push(Number(V%128n));V/=128n}dg.reverse();return String.fromCharCode(...dg.slice(0,D-tl))}
let payload,th;
for(th of ['9e6','8e6','7e6','6e6','5e6','4e6','3e6','2e6','1e7']){payload=encode(+th);if(payload&&!payload.includes('*/')&&!payload.endsWith('*'))break;payload=null}
if(!payload)throw 'no */-free encoding';
const prog=tmpl.replace(/R<\de\d/,'R<'+th).replace('DATA',()=>payload);
fs.writeFileSync(process.argv[3],prog);
// self-check with the real program
{const got=[];new Function('console',prog)({log:s=>{got.push(s)}});
 if(got.length!==W.length||new Set(got).size!==W.length||!got.every(w=>W.includes(w)))throw 'SELF-CHECK FAILED '+got.length}
console.error('est',r.total.toFixed(1),'payload',payload.length,'code',Buffer.byteLength(prog)-payload.length,'total',Buffer.byteLength(prog),'th',th,'nk',r.nk);
