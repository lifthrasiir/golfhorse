// node mkp.js "HIT line" out.js : exact build of the recursive pokemon template
const fs=require('fs');const W=fs.readFileSync(__dirname+'/../../pokemon.txt','utf8').split('\n').filter(Boolean),SET=new Set(W),PRE=new Set;for(const w of W){let p='';PRE.add(p);for(const c of w)PRE.add(p+=c)}
const [,tot,head,th,o,tl,names,ctx,,alpha,r0,um]=process.argv[2].split('\t');const hn=[...head.slice(0,-2)].filter((x,i)=>i%2==0),taken=new Set(hn),hk=head.length;
const nm={};['S','K','A','l'].forEach((x,i)=>{if(hn[i])nm[x]=hn[i]});const tailIds=['S','K','A','l','D','s'].slice(hn.length);[...(names=='-'?'':names)].forEach((n,q)=>{nm[tailIds[q]]=n;taken.add(n)});
const pool=[...'$ABDFRXVilshjkctybuvwxzGHIJKLMNOPQSTUWYZ_adefgmnopqr'].filter(x=>!taken.has(x));for(const id of ['F','S','K','A','l','D','s','R','B','X','h','i','j','k','c','b','y','t'])if(!nm[id]){const q=pool.includes(id)?id:pool[0];nm[id]=q;pool.splice(pool.indexOf(q),1)}
const rnd=+o<10?'|'+o:'^'+(o-9);const thS=String(+th).replace(/0+$/,z=>+th<100?z:'e'+z.length);
const el={0:'0',2:'2',1:'t=1',3:'3','~':'~K','-':'-K',u:'A-20'};
const PS=['S','K','A','l','D=s=>'];const np=hn.length,comma=hk==2*np+2;const par=PS.slice(0,np).join()+(comma?',':'')+'/*\x01*/'+(comma?'':',')+PS.slice(np).join();
let T=`R=X=i=${r0};F=(${par}[${ctx.split(',').map(x=>el[x])}].map((j,k)=>j>K||(c=F[c=S.slice(K-j)+s+j]=F[c]||[2,1],R<${thS}&&(R*=B=142,h=h/B|0||(${r0==1?'F+0':'0+F'}).charCodeAt(i++)+15,X=X*B-h--%B),t*=(c[1]/c[0])**(k**.2-.8),c)).map(c=>c[b=X>y|0]-=~b,R-=y=R/++t${rnd})|b?X-=y:!(R=y))=>D(l)&&!D(~l>>3,l?F(S+"${alpha}"[l],-~K,${["2*A&2|l<7","A%3*3^l<7","3*A%9^l<7"][+um||0]}):console.log(S))||F(S,K,A,-~l);F(h='')`;
// oracle trace
let O=T.replace('\x01','').replace(/R<\w+&&\(.*?-h--%B\)/,'N++').replace(`R-=y=R/++t${rnd})|b?X-=y:!(R=y)`,'E.push(N,q,1+t))&&q').replace('b=X>y|0','b=q').replace('D=s=>[','D=(s,x,q=N=+Q(s,S,l,"'+alpha+'"),z=N=0)=>[');
const E=[],out=[];const Q=(s,p,l,al)=>{l=l||0;if(s===undefined||s>=0){return s?!!al[l]&&PRE.has(p+al[l]):SET.has(p)}for(let k=l+1;k<al.length;k++)if(PRE.has(p+al[k]))return 1;return 0};
new Function('console','E','Q','var N;'+O)({log:x=>out.push(x)},E,Q);if(out.length!=W.length)throw 'trace '+out.length;
let id=0;for(let q=0;q<E.length;q+=3)id+=Math.log(E[q+1]?E[q+2]/(E[q+2]-1):E[q+2]);
const ren=t=>{const m=nm;return t.split(/("_[^"]*")/).map((p,i)=>i%2?p:p.replace(/(?<![.\w$'])[A-Za-z](?![\w$])/g,x=>m[x]||x)).join('')};
let F2=ren(T);
const [pre,post]=F2.split('\x01');const hd=pre.slice(pre.indexOf('(')+1);if(hd!=head)throw 'head '+hd;const tail=[...post.slice(0,+tl)].map(c=>c.charCodeAt()+15);
const TH=+th,rm=+o;let R=+r0;const dg=[];const add=v=>{let k=dg.length-1;while(v>0){const s=dg[k]+v;dg[k]=s%142;v=Math.floor(s/142);k--}};
let mg=1;for(let q=0;q<E.length;q+=3){for(let r=0;r<E[q];r++)if(R<TH)R*=142,dg.push(0);const g=R/E[q+2],y=R-(rm<10?g|rm:g^(rm-9));mg=Math.min(mg,Math.abs(g-Math.round(g))/g);if(E[q+1]?y<1:y>=R||y<0)throw 'enc';if(E[q+1])R=y;else{add(y);R-=y}}
const n=dg.length,t=tail.length;let low=0n,M=1n,G=0n;for(let k=n-t;k<n;k++){low=low*142n+BigInt(dg[k]);M*=142n;G=G*142n+BigInt(tail[k-n+t])}const ca=((G-low)%M+M)%M;if(ca>=BigInt(R))throw 'tail '+post.slice(0,+tl);add(Number(ca));
[...head].forEach((c,i)=>{if(dg[i]!=c.charCodeAt()+15)throw 'head mismatch'});
function pack(D){const n=D.length,f=Array(n+1).fill(1e9),pr=[];f[0]=0;const val=(i,l)=>{let v=0;for(let q=l-1;q>=0;q--)v=v*142+D[i+q]+1;return v-15};
 for(let i=0;i<n;i++){if(f[i]>1e8)continue;const go=(l,c)=>{if(f[i]+c<f[i+l])f[i+l]=f[i]+c,pr[i+l]=l};let v=val(i,1);if(v>=0)go(1,1);for(const l of[2,3]){if(i+l>n)continue;v=val(i,l);if(v>=0&&v<65536&&(v<0xd800||v>0xdfff))go(l,v<128?1:v<2048?2:3)}
  if(i+6<=n){v=val(i,3);const u=val(i+3,3);if(v>=0xd800&&v<0xdc00&&u>=0xdc00&&u<0xe000)go(6,4)}}
 let s='',i=n;const st=[];while(i){st.push([i-pr[i],pr[i]]);i-=pr[i]}for(const[a,l]of st.reverse()){if(l==6)s+=String.fromCharCode(val(a,3),val(a+3,3));else s+=String.fromCharCode(val(a,l))}return s}
const s=pack(dg.slice(head.length,n-t).map(x=>(x+141)%142));if(s.includes('*/')||/\*$/.test(s))throw 'comment';const p=pre+s+post;if(Buffer.from(p).toString()!==p)throw 'utf8';fs.writeFileSync(process.argv[3],p);console.log('bytes',Buffer.byteLength(p),'code',Buffer.byteLength(pre+post),'ideal',(id/Math.log(142)).toFixed(3),'predicted',tot,'min gap',mg.toExponential(1));
