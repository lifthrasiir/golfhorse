// tm.js: build decoder source from parts; score it with oracle decisions (ideal payload). usage: node tm.js al list H cls V m0 q0 base
const fs=require('fs');
exports.src=(o)=>`R=$=i=b=2;F=(X,y/*DATA*/,A,l,D=s=>[${o.f}].map((j,k)=>(c=F[c=[X.slice(y-j),s>>${o.h},j${o.k?',k':''}]]=F[c]||[${o.w||1},${o.q0}],R<1e5&&(R*=B=142,h=h/B|0||(0+F).charCodeAt(i++)+15,$=$*B-h--%B),t*=c[0],c)${o.m0?',t='+o.m0:''}).map(c=>c[0]*=${o.base}**(g/(c[1]+=g*g)),R-=V=R/++t|3,g=(b=$>V)-1+1/t)|b?$-=V:!(R=V))=>D(l)&&!D(~l${o.ms||'>>3'},l?F(X+"${o.al}"[l],-~y,${o.u}):console.log(X))||F(X,y,A,-~l);F(h='')`;
exports.score=(src,words)=>{ // trie oracle
  let bits=0;const T={};for(const w of words){let t=T;for(const c of w)t=t[c]=t[c]||{};t._=1}
  // replace coder by oracle: decision for D(s) in state X,l known via alphabet
  const al=src.match(/"([^"]+)"\[l\]/)[1],A=[...al];if(A.length!=al.length)throw 1;
  let s=src.replace(/R<1e5&&\(.*?--%B\),/,'').replace('R-=V=R/','').replace('|3,g=(b=$>V)',',g=(b=ORA(X,l,s,t))').replace(/\|b\?\$-=V:!\(R=V\)\)/,'|b)');
  const out=[];let N=0;
  const node=X=>{let t=T;for(const c of X)t=t[c];return t};
  const ORA=(X,l,s,t)=>{const n=node(X),idx=c=>c=='_'?0:al.indexOf(c);const ks=Object.keys(n).map(idx);l=l|0;const isL=MODE.v===0;let r;
    if(isL){r=ks.includes(l);if(r)MODE.v=1}else{r=ks.some(k=>k>l);MODE.v=0}
    // after "yes" on a letter the child subtree runs before M: MODE handled by stack
    bits-=Math.log2(r?1-1/t:1/t);N++;return r};
  const MODE={get v(){return st.length&&st[st.length-1]},set v(x){st[st.length-1]=x}};const st=[0];
  // determine kind from s: letters pass s===l, M passes ~l>>3
  const ORA2=(X,l,s,t)=>{const n=node(X);const ks=Object.keys(n).map(c=>c=='_'?0:al.indexOf(c));const L=l|0;let r=s===l?ks.includes(L):ks.some(k=>k>L);bits-=Math.log2(r?1-1/t:1/t);N++;return r};
  new Function('ORA','console',s)(ORA2,{log:x=>{out.push(x)}});
  const ok=out.length==words.length&&[...out].sort().join()==[...words].sort().join();
  return {bytes:bits/Math.log2(142),N,ok};};
if(require.main===module){const [,,al,f,h,u,m0,q0,base,k,w,ms]=process.argv;const words=fs.readFileSync('/home/user/entry2/pokemon/pokemon.txt','utf8').trim().split('\n');
 const src=exports.src({al,f,h,u,m0,q0:q0||'1',base:base||"2",k:+k,w,ms});const t=Date.now();const r=exports.score(src,words);const code=Buffer.byteLength(src)-4;console.log(src);console.log('code',code,'ideal',r.bytes.toFixed(2),'TOTAL',(code+r.bytes).toFixed(2),'N',r.N,'ok',r.ok,Date.now()-t,'ms');}
exports.raw=(s,al,words)=>{let bits=0;const T={};for(const w of words){let t=T;for(const c of w)t=t[c]=t[c]||{};t._=1}
 const ORA=(X,l,s,t)=>{let n=T;for(const c of X)n=n[c];const ks=Object.keys(n).map(c=>c=='_'?0:al.indexOf(c));const L=l|0,r=s===l?ks.includes(L):ks.some(k=>k>L);bits-=Math.log2(r?1-1/t:1/t);return r};
 new Function('ORA','console',s)(ORA,{log:_=>{}});return bits/Math.log2(142)};
