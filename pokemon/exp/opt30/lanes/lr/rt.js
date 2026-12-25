// rt.js: real template (flipped polarity), oracle score, and arithmetic-coder round trip with digits fed from an array
const fs=require('fs');const words=fs.readFileSync('/home/user/entry2/pokemon/pokemon.txt','utf8').trim().split('\n');
const src=exports.src=o=>`R=$=i=b=2;F=(X,y/*DATA*/,A,l,D=s=>[${o.f}].map((j,k)=>(c=F[c=[X.slice(y-j),s>>${o.h},j${o.k?',k':''}]]=F[c]||[${o.w||1},1],R<1e5&&(R*=B=142,h=h/B|0||(0+F).charCodeAt(i++)+15,$=$*B-h--%B),t*=c[0],c)).map(c=>c[0]*=2**(g/(c[1]+=g*g)),R-=V=R/++t|3,g=1/t-!(b=$>V))|b?!($-=V):R=V)=>D(l)&&!D(~l${o.ms||'>>3'},l?F(X+"${o.al}"[l],-~y,3*A%9^l<7):console.log(X))||F(X,y,A,-~l);F(h='')`;
exports.run=o=>{const s0=src(o),al=o.al,T={};for(const w of words){let t=T;for(const c of w)t=t[c]=t[c]||{};t._=1}
 // encoder: oracle b (b true = decision false), track intervals
 let L=0n,Lr=0n,bits=0,N=0,nd=0;const st={R:1};
 const O=(X,l,s,t)=>{let n=T;for(const c of X)n=n[c];const ks=Object.keys(n).map(c=>c=='_'?0:al.indexOf(c)),q=l|0,r=s===l?ks.includes(q):ks.some(k=>k>q);const V=st.R/t|3;bits-=Math.log2(r?1/t:1-1/t);N++;if(r){st.R=V}else{L+=BigInt(V);st.R-=V}return !r};
 const REN=()=>{if(st.R<1e5){st.R*=142;L*=142n;nd++}return 1};
 const enc=s0.replace(/R<1e5&&\(.*?--%B\),/,'REN(),').replace('R-=V=R/++t|3,g=1/t-!(b=$>V)','++t,g=1/t-!(b=O(X,l,s,t))').replace('|b?!($-=V):R=V)','|0||!b)');
 const T0=Date.now();new Function('O','REN','console',enc)(O,REN,{log(){}});const te=Date.now()-T0;
 // P in (L,L+R]; P=142^n-sum h_i 142^(n-i)
 let P=L+BigInt(st.R),v=142n**BigInt(nd)-P;const dg=[];for(let i=0;i<nd;i++){dg.unshift(Number(v%142n));v/=142n}
 const out=[];const dec=s0.replace('R=$=i=b=2','R=$=1;i=0;b=2').replace('h=h/B|0||(0+F).charCodeAt(i++)+15','h=DG[i++]');
 let ok;try{new Function('DG','console',dec)(dg,{log:x=>{out.push(x);if(out.length>800)throw 'over'}});ok=out.sort().join()==[...words].sort().join()}catch(e){ok=String(e)}
 const code=Buffer.byteLength(s0)-4,ideal=bits/Math.log2(142);return {code,ideal:+ideal.toFixed(2),TOTAL:+(code+ideal).toFixed(2),N,digits:nd,roundtrip:ok,encms:te}};
if(require.main===module){const [,,al,f,h,k,w,ms]=process.argv;const o={al,f,h,k:+k,w,ms};console.log(src(o));console.log(JSON.stringify(exports.run(o)))}
