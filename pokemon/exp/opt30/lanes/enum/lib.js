// exact JS evaluator: rows for an alphabet, cell ids per context expression, compiled candidates
const fs=require('fs');const W=fs.readFileSync(__dirname+'/pokemon.txt','utf8').split('\n').filter(Boolean);
const SET=new Set(W),PRE=new Map;for(const w of W){let p='';const cs=[...w];for(const c of cs){if(!PRE.has(p))PRE.set(p,new Set);PRE.get(p).add(c);p+=c}if(!PRE.has(p))PRE.set(p,new Set)}
const rows=(al,cls='3*A%9^l<7',mk='~l>>3')=>{const a=[...al],R=[];const C=new Function('A,l,y','return '+cls),M=new Function('l','return '+mk);
 const F=(X,y,A,l)=>{for(;;){const K=PRE.get(X);const b=l?K.has(a[l])&&!!a[l]:SET.has(X);R.push([X,y,A,l,l,+b]);if(b){if(l)F(X+a[l],-~y,C(A,l,y));let more=0;for(let q=-~l;q<35;q++)if(K.has(a[q])){more=1;break}
  R.push([X,y,A,l,M(l),more]);if(!more)return}l=-~l}};F('');
 const n=R.length,g=(i)=>Float64Array.from(R,r=>r[i]===undefined?NaN:+r[i]);return{n,R,y:g(1),A:g(2),l:g(3),s:g(4),b:Uint8Array.from(R,r=>r[5]),ids:new Map,cache:{}}};
// global id space per rows object; key expr default X.slice(y-j)+s+j
const ctx=(D,j,key='X.slice(y-j)+s+j',guard='j>y')=>{const h=j+'|'+key+'|'+guard;if(D.cache[h])return D.cache[h];const f=new Function('R','ids','n',`const o=new Int32Array(n);for(let q=0;q<n;q++){const[X,y,A,l,s]=R[q];let t;const j=${j};if(${guard||'false'}){o[q]=-1;continue}const c=${key};let i=ids.get(c);if(i===undefined)ids.set(c,i=ids.size);o[q]=i}return o`);return D.cache[h]=f(D.R,D.ids,D.n)};
// W: statement updating t from p,q (=c[0],c[1]),k ; UPD statement; I0,I1 init exprs
const LG=Math.log(142);
const comp=(o)=>{const{W='t*=(p/q)**(k**.2-.8)',U='v=-~b',I=['2','1'],T0='1',wk=0,js=0,fin=''}=o;const K=o.K||7;
 return new Function('D','cs','lim','S',`const{n,y:_y,A:_A,l:_l,s:_s,b:_b}=D,m=D.ids.size,P=S.P,Q=S.Q,KW=S.KW,IX=new Int32Array(${K});P.fill(NaN,0,m);let z=0;const K=${K};
 for(let e=0;e<n;e++){const y=_y[e],A=_A[e],l=_l[e],s=_s[e],b=_b[e];let t=${T0};
  for(let k=0;k<K;k++){const i=cs[k][e];IX[k]=i;if(i<0)continue;let p=P[i],q=Q[i];if(p!==p){${js?'const j=S.J[k][e];':''}p=P[i]=${I[0]};q=Q[i]=${I[1]}}${js?'const j=S.J[k][e];':''}${W};}
  ${fin};const x=t;t++;z+=b?Math.log(t):Math.log(t/x);if(!(z<lim))return z===z?1e9:NaN;
  ${o.pre||''};for(let k=0;k<K;k++){const i=IX[k];if(i<0)continue;const c0=P[i],c1=Q[i];let v;${js?'const j=S.J[k][e];':''}${U};if(b)Q[i]+=v;else P[i]+=v;${o.post||''}}}
 return z/${LG}`)};
const mkS=()=>({P:new Float64Array(1<<20),Q:new Float64Array(1<<20),KW:Float64Array.from({length:12},(_,k)=>k**.2-.8),J:null});
module.exports={rows,ctx,comp,mkS,LG};
