// from wordle/: node exp/v/mkr.js exp/v/w9857.json out 1 : recursive decoder with real-valued R from steerg wins; packs and verifies
const fs=require('fs'),cp=require('child_process'),W=__dirname+'/../../';
const {bits:mk}=require(W+'exp/bits.js'),B=145,BB=145n;
const f0=x=>String(x).replace(/^0\./,'.');
const ID=/(?<![\w$])(?<!(?<!\.)\.)[A-Za-z_$](?![\w$])/g;
function make(w){
 const T=String.fromCharCode(...w.codes),P=String.fromCharCode(...w.Z);
 const real=!process.env.INT;
 const t='R=i=1;F=(@)=>{for(c of Y="'+w.Y+'")t=1,(G=(s,z,e="'+T+'"[s],q="'+P+'"[C="charCodeAt"](s),E=[!k,d=D.length-4,s],w=F[E]||s/'+w.w0d+')=>e?(R<'+w.th.toExponential().replace('+','')+'&&(R*=B=145,h=h/B|0||(y=-~(F+0)[C](i++)%65534)+(y>>11?'+w.O/1e3+'e3:17),X=X*B+--h%B),e=F[e+=[c,...D.padStart(4),J,d||c,k,/(.)\\1/.test(D+c)].map((x,i)=>[,x,Y.search(x)<6][e[C]()/3**i%3|0])]=F[e]||[.9**q*B,'+f0(w.a0)+'],t*=(z=e[0]/e[1])**w,G(++s),e[F[E]=w-(a-1/t)*(z**'+f0(w.eps)+'-1)/s,+a]+=2**(a-a*q%8)):a=X<('+(real?'R/=++t))(0),a||k++|(X+=~R,R*=t-1,':'y=R/++t'+w.rmstr+'))(0),a?R=y:k++|(X-=y,R-=y,')+'d?F:console.log)(D+(J=c))};F(X=h=\'\')';
 const used=[...new Set(t.replace(/"[^"]*"/g,'""').match(ID))];
 const S=w.sch,Q=w.HK>=5?w.qch:null,K=w.HK==7?w.kch:null;
 const free=[...'klmnopqrstuvwxyzabcdefghijABCDEFGHIJKLMNOPQRSTUVWXYZ_$'].filter(n=>n!=S&&n!=Q&&n!=K);
 const map={D:S,J:Q||'?',k:K||'?'};
 let k='k';while(k==S||k==Q)k=k=='k'?'a':String.fromCharCode(k.charCodeAt()+1);
 let z='z';while(z==S||z==Q||z==k)z=z=='z'?'A':String.fromCharCode(z.charCodeAt()+1);
 if(!Q)map.J=z;if(!K)map.k=k; // same choice as steerg's tail_digits
 const tk=new Set([map.D,map.J,map.k]);
 for(const v of used)if(!(v in map))map[v]=tk.has(v)?null:(tk.add(v),v);
 for(const v of used)if(map[v]===null){const n=free.find(n=>!tk.has(n));tk.add(n);map[v]=n}
 let o=t.split(/("[^"]*")/).map((p,i)=>i%2?p:p.replace(ID,m=>map[m]||m)).join('');
 const[a,b,c]=[map.D,map.J,map.k];
 return{t:o.replace('@',()=>({4:`${a},/*DATA*/${b},${c}=0`,5:`${a},${b}/*DATA*/,${c}=0`,6:`${a},${b},/*DATA*/${c}=0`,7:`${a},${b},${c}/*DATA*/=0`})[w.HK]),c:t.replace('@','D,J,k=0')};
}
const val=(c,O)=>(c=(c+1)%65534)>>11?c+O:c+17,digs=(c,O)=>{const o=[];for(let h=val(c,O);h;h=h/B|0)o.push(--h%B);return o};
const memo={};
function trace(c,Y){if(memo[c])return memo[c];const bits=mk(Y),Q=[],out=[];let j=0;
 let s=c.replace(/R<\de\d&&\(.*?--h%B\),/s,'').replace(/a=X<\(.*?\)\)\(0\),a(\|\||\?R=y:)/,'(a=!__T[__I++],__Q.push(++t)))(0),a||').replace('X+=~R,R*=t-1,','').replace('X-=y,R-=y,','');
 new Function('__T','__Q','console','var __I=0,B=145,__b;'+s)(bits,Q,{log:x=>out.push(x)});
 if(new Set(out).size!=12947||out.length!=12947||Q.length!=bits.length)throw 'trace';return memo[c]={bits,Q}}
function build(w){
 const{t,c}=make(w),{bits,Q}=trace(c.replace(/R<\de\d/,'R<1e5').replace(/\+\+t[|^]\d/,'++t|5').replace(/\?\d+e3:17/,'?1e3:17'),w.Y),O=w.O;
 const pre=t.match(/F=(\(.*?\/\*)DATA/)[1],after=t.slice(t.indexOf('DATA*/')+4);
 const head=[...pre.slice(1)].flatMap(c=>digs(c.charCodeAt(),O)),tail=[...after.slice(0,8)].flatMap(c=>digs(c.charCodeAt(),O));
 let R=1,L=0n,D=0,ideal=0,mind=1;
 Q.forEach((p,j)=>{while(R<w.th)R*=B,L*=BB,D++;R/=p;ideal-=Math.log2(bits[j]?1-1/p:1/p);
  if(bits[j]){const f=R-Math.floor(R);mind=Math.min(mind,Math.min(f,1-f)/R);L+=BigInt(Math.floor(R)+1);R*=p-1}});
 for(let tl=6;tl>=0;tl--){let tv=0n;for(const d of tail.slice(0,tl))tv=tv*BB+BigInt(d);const M=BB**BigInt(tl),V=L+((tv-L)%M+M)%M;
  if(V>=L+BigInt(Math.floor(R)))continue;
  const dg=[];let v=V;for(let j=0;j<D;j++)dg.push(Number(v%BB)),v/=BB;dg.reverse();
  if(head.some((d,i)=>dg[i]!=d))continue;
  const pd=dg.slice(head.length,D-tl),cs=[];let ok=1;
  for(let k=pd.length-1;k>=0&&ok;){const x=pd[k];let y;if(x>=16)y=x-16,k--;else if((y=(x+1)*B+pd[k-1]-16)<=2047)k-=2;else{y=((x+1)*B+pd[k-1]+1)*B+pd[k-2]+1-O;k-=3;if(!(y>=2048&&y<=65533)||(y-1>=55296&&y-1<57344))ok=0}if(k<-1||!(y>=0))ok=0;cs.push(y?y-1:65533)}
  if(!ok)continue;const P=String.fromCharCode(...cs.reverse());if(P.includes('*/'))continue;
  const prog=t.replace('DATA',()=>P),b=[],u=Buffer.from(prog);if(u.toString()!=prog)continue;
  for(let i=0;i<u.length;i++)if(u[i]==0xef&&u[i+1]==0xbf&&u[i+2]==0xbd)b.push(255),i+=2;else b.push(u[i]);
  return{bytes:Buffer.from(b),t,code:Buffer.byteLength(t)-4,ideal:ideal/Math.log2(B),total:b.length,mind}}
 return null}
module.exports={make,build};
if(require.main===module){let best=1e9;for(const w of JSON.parse(fs.readFileSync(process.argv[2])).reverse().slice(0,+(process.argv[4]||5))){
 const r=build(w);if(!r){console.log('fail',w.total);continue}console.log('built',r.total,'code',r.code,'payload',r.total-r.code,'ideal',r.ideal.toFixed(2),'HK',w.HK,'th',w.th,'min rel dist',r.mind);
 if(r.total<best){best=r.total;fs.writeFileSync(process.argv[3]+'.js',r.bytes);fs.writeFileSync(process.argv[3]+'.tmpl.js',r.t)}}
 if(best<1e9)console.log(cp.execSync(`node ${W}verifier.js ${W}wordle.txt ${process.argv[3]}.js 2>&1`).toString())}
