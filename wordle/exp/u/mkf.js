// from wordle/: node exp/u/mkf.js exp/u/w9883.json out 1 : flipped-polarity templates from steerf wins -> build, verify
const fs=require('fs'),cp=require('child_process'),W=__dirname+'/../../';
const lib=require(W+'build/lib.js'),{bits:mk,W:WL}=require(W+'exp/bits.js');
const RMS=['|0','|1','|2','|3','|4','|5','|6','|7','|8','|9','^1','^2','^3','^4','^5','^6','^7','^8','^9'];
const ID=/(?<![\w$])(?<!(?<!\.)\.)[A-Za-z_$](?![\w$])/g;
const ren=(t,map)=>t.split(/("[^"]*")/).map((p,i)=>i%2?p:p.replace(ID,m=>map[m]||m)).join('');
const QM=+process.env.QM||0;
function tmpl(w){
 const fmt=x=>String(x).replace(/^0\./,'.');const T=String.fromCharCode(...w.codes),P=String.fromCharCode(...w.Z);
 const den=QM?`(${fmt(w.a0)}+(F[e+1]${QM>1?'*'+QM:''}>>q%8))`:`(~~F[e+1]*2**(1-q%8)+${fmt(w.a0)})`;
 let t=`R=i=1;F=(j,z,k/*DATA*/=0)=>{for(c of Y="${w.Y}")E=!k+[d=j.length-4,t=1],[..."${T}"].map((e,s)=>(e+=[c,...j.padStart(4),z,d||c,k,/(.)\\1/.test(j+c)].map((x,i)=>[,x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<${w.th.toExponential().replace('+','')}&&(R*=B=145,h=h/B|0||(y=-~(F+0)[C](i++)%65534)+(y>>11?${w.O/1e3}e3:17),X=X*B+--h%B),q="${P}"[C](s),t*=(F[s]=(~~F[e+0]+.9**q*B)/${den})**(F[E+s]=F[E+s]||s/${w.w0d}),e)).map((e,s)=>F[F[E+s]-=(a-1/t)*(F[s]**${fmt(w.eps)}-1)/++s,e+=+a]=-~F[e],a=X<(y=R/++t${RMS[w.rm]})),a?R=y:k++|(X-=y,R-=y,d?F:console.log)(j+(z=c))};F(X=h='')`;
 const HK=w.HK,fixed=[w.sch,HK>=5?w.qch:null,HK==7?w.kch:null],used=new Set(fixed.filter(Boolean));
 const code=t.replace(/"[^"]*"/g,'""');const ids=[...new Set(code.match(ID))];
 const free=[...'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_$'].filter(n=>!ids.includes(n)&&!used.has(n));
 const map={};const pick=(p,o)=>{for(const n of o)if(!used.has(n)){used.add(n);return n}};
 map.j=w.sch;const zo=['z',...Array.from({length:26},(_,i)=>String.fromCharCode(65+i))],ko=['k',...'abcdefghij'];
 // same choice order as tail_digits
 let k='k';while(k==w.sch||k==w.qch)k=k=='k'?'a':String.fromCharCode(k.charCodeAt()+1);
 let z='z';while(z==w.sch||z==w.qch||z==k)z=z=='z'?'A':String.fromCharCode(z.charCodeAt()+1);
 map.z=HK>=5?w.qch:z;map.k=HK==7?w.kch:k;
 const tk=new Set(Object.values(map));const fr=[...'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_$'].filter(n=>!ids.includes(n)&&!tk.has(n));
 for(const v of ids)if(!(v in map)&&tk.has(v))map[v]=fr.shift();
 const canon=t;t=ren(t,map);const[S,Z,K]=[map.j,map.z,map.k];
 const pr={4:`${S},/*DATA*/${Z},${K}=0`,5:`${S},${Z}/*DATA*/,${K}=0`,6:`${S},${Z},/*DATA*/${K}=0`,7:`${S},${Z},${K}/*DATA*/=0`}[HK];
 return{canon,O:w.O,t:t.replace(/=\([^)]*\)=>/,'=('+pr+')=>'),F:map.F||'F'};
}
let cur;const memo={};
lib.trace=()=>{const{canon,t}=cur,Y=canon.match(/Y="([a-z]+)"/)[1];const bits=mk(Y);
 if(!memo[canon]){const s=canon.replace(/R<[\de]+&&\(R\*=B=145,h=.*?X=X\*B\+--h%B\),/,'').replace(/a=X<\(y=R\/\+\+t[|^]\d\)/,'a=!__T[__I++],__Q.push(++t)').replace('a?R=y:','a||').replace('(X-=y,R-=y,d?','(d?').replace('R=i=1;','').replace('/*DATA*/','');
  const out=[],Q=[];new Function('__T','__Q','console','var __I=0,B=145;'+s)(bits,Q,{log:s=>out.push(s)});
  if(out.length!=WL.length||new Set(out).size!=WL.length||Q.length!=bits.length)throw'trace mismatch';
  let id=0;Q.forEach((p,j)=>id-=Math.log2(bits[j]?1-1/p:1/p));memo[canon]={Q,id}}
 const{Q,id}=memo[canon],rm=canon.match(/\+\+t([|^])(\d)/);
 return{tmpl:t.replace(cur.F+'=(','F=('),bits:Array.from(bits,b=>+!b),Q,div:true,OR:+rm[2],XR:rm[1]=='^',T:+canon.match(/R<([\de]+)/)[1],B:145,R0:1,O:cur.O,FD:true,ideal:id}};
const{build}=require(W+'build/build.js');
module.exports={tmpl};
if(require.main===module){let best=null;for(const w of JSON.parse(fs.readFileSync(process.argv[2])).slice(0,+(process.argv[4]||10))){cur=tmpl(w);
 if(cur.F!='F'){console.log('F renamed, skip');continue}
 const r=build(cur.t,{Ts:[w.th]});if(!r){console.log('fail',w.total,w.HK);continue}
 console.log('built',r.total,'code',r.code,'payload',r.payload,'ideal',r.ideal.toFixed(2),'HK',w.HK,w.th,w.rmstr);
 if(!best||r.total<best){best=r.total;fs.writeFileSync(process.argv[3]+'.js',r.bytes);fs.writeFileSync(process.argv[3]+'.tmpl.js',cur.t)}}
 if(best)console.log(best,cp.execSync(`node ${W}verifier.js ${W}wordle.txt ${process.argv[3]}.js 2>&1`).toString().trim())}
