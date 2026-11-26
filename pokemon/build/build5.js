// usage: node build5.js tmpl.js out.js   (or require(): build(tmplText) -> {prog,payload,th,...})
// Event-trace encoder for both digit readers:
//   7-bit:    R<TH&&(R<<=7,X=X<<7|(F+0).charCodeAt(i++))
//   base 141: R<TH&&(R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141)
// In base 141 a 1-byte char is one digit 13..140 and a 2-byte char (U+0080..U+07FF) is two digits,
// low one first, with the top one in 0..12; the digit list is parsed into chars from its end.
const fs=require('fs');const {W,SET,PRE}=require('../exp/cm.js');
// true decisions of the trie DFS; o.invE: E is 1 for a non-word (D`E`||console.log); o.invM: M is 1 for no more children (for(;!D(e...); o.invL: L is 1 for a miss (for(;D(++l);)
function mk(ORD,o){ORD=[...ORD];const A=ORD.length,out=[];
  (function G(s){let last=-1;const has=c=>PRE.has(s+ORD[c]);out.push(+(SET.has(s)!=!!o.invE));
    for(;;){let m=0;for(let c=last+1;c<A;c++)if(has(c))m=1;out.push(+(m!=!!o.invM));if(!m)break;let c=last+1;for(;;c++){out.push(+(has(c)!=!!o.invL));if(has(c))break}G(s+ORD[c]);last=c}})('');
  return out}
const RN7=/R<(\de\d)&&\(R<<=7,X=X<<7\|\(F\+0\)\.charCodeAt\(i\+\+\)\)/;
const RN141=/R<(\de\d)&&\(R\*=141,h=\(h\/141\|0\)\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+14,X=X\*141\+--h%141\)/;
const DEC=/R=\(b=X<\(y=R\/(\+\+t)\|0\)\)\?y:\(X-=y,R-y\)/;
const WR=/\(R>>=(\d),m=X\/R\|0,X%=R,([^()]*)\)/;
// Templates keep the weight read in the canonical form above (the tools match it); the emitted program gets this shorter
// equivalent: m = (X - X%R)/R, and `||` binds looser than `-`, so the parentheses go too.
const golf=t=>t.replace(/\|\|\(R>>=(\d),m=X\/R\|0,X%=R,([^()]*)m([^()]*)\)/,(_,n,a,b)=>'||'+a+'(X-(X%=R>>='+n+'))/R'+b)
  .replace('h=(h/141|0)||','h=h/141|0||'); // `|` binds tighter than `||`
const cache={};
function parse(tmpl){
  tmpl=tmpl.replace(/\n$/,'');
  const ORD=tmpl.match(/(")([^"]{30,})"\[/)[2];
  if(/l<0>e/.test(tmpl))throw 'unsupported';const o={invE:/D`E`\|\|/.test(tmpl),invM:/for\(;!D\(e/.test(tmpl),invL:/for\(;D\(\+\+l\)/.test(tmpl)};
  const key=ORD+JSON.stringify(o);const bits=cache[key]||(cache[key]=mk(ORD,o));
  const B=RN141.test(tmpl)?141:128,RN=B==141?RN141:RN7;
  if(!RN.test(tmpl)||!DEC.test(tmpl))throw 'pattern not found';
  return {tmpl,bits,B,RN,R0:/R=i=3/.test(tmpl)?3:1};
}
// events: 0 = renorm slot, -1-m = uniform symbol m of 2**wb, [b,den] = decision
function trace(P,levels){
  const wr=P.tmpl.match(WR);
  let t=P.tmpl.replace(P.RN,'EV.push(0)').replace(DEC,(m,a)=>'(b=!!T[I++],EV.push([b,'+a+']))');
  if(wr)t=t.replace(WR,'(m=WT(m),EV.push(-1-m),'+wr[2]+')');
  const EV=[],out=[];
  new Function('T','EV','WT','console','var I=0;'+t)(P.bits,EV,levels,{log:s=>{out.push(s)}});
  if(out.length!==W.length||new Set(out).size!==W.length||!out.every(w=>W.includes(w)))throw 'trace output mismatch '+out.length;
  let ideal=0;for(const e of EV)if(e&&e.length)ideal-=Math.log2(e[0]?1/e[1]:1-1/e[1]);
  return {EV,ideal,wb:wr?+wr[1]:0};
}
function pack141(dg){const cs=[];for(let j=dg.length-1;j>=0;){const d=dg[j--];if(d>=13)cs.push(d-13);else{if(j<0)return null;cs.push(141*d+dg[j--]+128)}}return String.fromCharCode(...cs.reverse())}
function encode(P,T,TH){
  const B=P.B,Bn=BigInt(B),TAIL=golf(P.tmpl).slice(P.tmpl.indexOf('DATA')+4).slice(0,24);
  if(/[^\x00-\x7f]/.test(TAIL))throw 'non-ascii tail';
  let R=P.R0,L=0n,D=0;
  for(const e of T.EV){
    if(e===0){if(R<TH){R*=B;L*=Bn;D++;if(R>=2**31)return null}}
    else if(typeof e=='number'){R>>=T.wb;if(R<1)return null;L+=BigInt((-1-e)*R)}
    else{const y=R/e[1]|0;if(y<1||y>=R)return null;if(e[0])R=y;else{L+=BigInt(y);R-=y}}}
  let V,tl;for(tl=Math.min(TAIL.length,D);tl>=0;tl--){let tv=0n;for(const c of TAIL.slice(0,tl))tv=tv*Bn+BigInt(c.charCodeAt()+(B==141?13:0));
    const M=Bn**BigInt(tl);V=L+(((tv-L)%M)+M)%M;if(V<L+BigInt(R))break}
  if(V>=Bn**BigInt(D))return null; // the decoder starts from X=0, so with R=i=3 it only sees the lower third of the initial range
  const dg=[];for(let j=0;j<D;j++){dg.push(Number(V%Bn));V/=Bn}dg.reverse();dg.length=D-tl;
  return B==141?pack141(dg):String.fromCharCode(...dg);
}
function build(src,levels){
  const P=parse(src),T=trace(P,levels);let best=null;
  for(const th of ['9e6','8e6','7e6','6e6','5e6','4e6','3e6','2e6','1e7']){const p=encode(P,T,+th);
    if(!p||p.includes('*/')||p.endsWith('*'))continue;
    const n=Buffer.byteLength(p);if(!best||n<best.n)best={n,th,payload:p}}
  if(!best)throw 'no encoding';
  const prog=golf(P.tmpl).replace(/R<\de\d/,'R<'+best.th).replace('DATA',()=>best.payload);
  const got=[];new Function('console',prog)({log:s=>{got.push(s)}});
  if(got.length!==W.length||new Set(got).size!==W.length||!got.every(w=>W.includes(w)))throw 'SELF-CHECK FAILED '+got.length;
  const total=Buffer.byteLength(prog);
  return {prog,total,payload:best.n,code:total-best.n,th:best.th,B:P.B,ideal:T.ideal/Math.log2(P.B==141?141.56:128)};
}
module.exports={build,parse,trace,encode,RN7,RN141,DEC,WR};
if(require.main===module){const r=build(fs.readFileSync(process.argv[2],'utf8'));if(process.argv[3])fs.writeFileSync(process.argv[3],r.prog);
  console.error('ideal',r.ideal.toFixed(1),'payload',r.payload,'code',r.code,'total',r.total,'th',r.th,'base',r.B)}
