// node mk.js a alpha th rm tl out.js  -> exact build of the 354 B template
const LIST=process.env.LIST||'[3,2,V=1,0,-z]';const fs=require('fs');const G=__dirname+'/../../';
const tmpl=(a,al,th,rm,data)=>`F=D=>/*${data}*/${LIST}.map((j,k)=>(c=F[c=$.slice(-j)+j+D]=F[c]||[z,z/3],R<${String(+th).replace(/0+$/,z=>'e'+z.length)}&&(R*=B=142,h=h/B|0||(F+0).charCodeAt(++i)+15,X=X*B-h--%B),V*=(c[1]/c[0])**(D<0?k/6:${a}-!j),c)).map(c=>c[X>y|0]+=z,R-=y=R/++V${rm<10?'|'+rm:'^'+(rm-9)})|X>y?X-=y:!(R=y);for([$,z]of Q=[[h="",X=R=i=4]])for(l=-1;F(++l)?F(~l>>3,l?Q.push([$+"_${al}"[l],z*2|l>5]):console.log($)):1;);`;
const W=fs.readFileSync(G+'ten-hundred.txt','utf8').split('\n').filter(Boolean),SET=new Set(W),PRE=new Set;for(const w of W)for(let i=0;i<=w.length;i++)PRE.add(w.slice(0,i));
function trace(a,al){let t=tmpl(a,al,'10000',0,'');const rd=t.match(/R<1e4&&\(.*?-h--%B\)/)[0];t=t.replace(rd,'0').replace('R-=y=R/++V|0)|X>y?X-=y:!(R=y)','y=O(D,$,l),X=0,E.push(+y,++V),y)|y').replace('X>y|0','y|0');
 const E=[],out=[];const O=(D,s,l)=>D>=0?(D?D<27&&PRE.has(s+al[D-1]):SET.has(s)):[...al].some((c,k)=>k>=l&&PRE.has(s+c));new Function('O','E','console',t)(O,E,{log:s=>out.push(s)});if(out.length!=W.length)throw 'trace '+out.length;return E}
const[,,a,al,th,rm,tl,out]=process.argv;const E=trace(a,al);let id=0;for(let q=0;q<E.length;q+=2)id-=Math.log(E[q]?1-1/E[q+1]:1/E[q+1]);console.log('ideal',(id/Math.log(142)).toFixed(3),'dec',E.length/2);
const r=encode(E,+th,+rm,tmpl(a,al,th,+rm,'\x01').split('\x01')[1],+tl);if(!r)throw 'no encoding';const p=tmpl(a,al,th,+rm,r);fs.writeFileSync(out,p);if(Buffer.from(p).toString()!==p)throw 'utf8';console.log('bytes',Buffer.byteLength(p),'payload',Buffer.byteLength(r),'code',Buffer.byteLength(p)-Buffer.byteLength(r));
function encode(E,TH,rm,tail,tl){const dg=[];let R=4;const add=(v)=>{let k=dg.length-1;while(v>0){if(k<0)throw 'overflow: C>=1/R0';const s=dg[k]+v;dg[k]=s%142;v=Math.floor(s/142);k--}};
 for(let q=0;q<E.length;q+=2){for(let r=0;r<5;r++)if(R<TH)R*=142,dg.push(0);const g=R/E[q+1],y=R-(rm<10?g|rm:g^(rm-9));if(E[q]?y<1:y>=R||y<0)return;if(E[q])R=y;else{add(y);R-=y}}
 const D=dg.length;const T=[...tail.slice(0,tl)].map(c=>c.charCodeAt()+15);let low=0n,t=0n,M=1n;for(let k=D-tl;k<D;k++){low=low*142n+BigInt(dg[k]);M*=142n;t=t*142n+BigInt(T[k-D+tl])}const ca=((t-low)%M+M)%M;if(ca>=BigInt(R))return;add(Number(ca));return pack(dg.slice(0,D-tl).map(x=>(x+141)%142))}
function pack(D){const n=D.length,f=Array(n+1).fill(1e9),pr=[];f[0]=0;const val=(i,l)=>{let v=0;for(let q=l-1;q>=0;q--)v=v*142+D[i+q]+1;return v-15};
 for(let i=0;i<n;i++){if(f[i]>1e8)continue;const go=(l,c)=>{if(f[i]+c<f[i+l])f[i+l]=f[i]+c,pr[i+l]=l};let v=val(i,1);if(v>=0)go(1,1);
  for(const l of[2,3]){if(i+l>n)continue;v=val(i,l);if(v<65536&&(v<0xd800||v>0xdfff))go(l,v<2048?2:3)}
  if(i+6<=n){v=val(i,3);const u=val(i+3,3);if(v>=0xd800&&v<0xdc00&&u>=0xdc00&&u<0xe000)go(6,4)}}
 if(f[n]>1e8)return;let s='',i=n;const st=[];while(i){st.push([i-pr[i],pr[i]]);i-=pr[i]}for(const[a,l]of st.reverse()){if(l==6)s+=String.fromCharCode(val(a,3),val(a+3,3));else s+=String.fromCharCode(val(a,l))}if(s.includes('*/')||/\*$/.test(s))return;return s}
