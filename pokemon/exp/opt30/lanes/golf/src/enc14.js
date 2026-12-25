// node enc14.js linesfile n "Dlist" states tag "tmlist" : encode with free identifiers in the tail; verified improvements go to ../best.js
const fs=require('fs'),{spawnSync,execFileSync}=require('child_process');const [,,lf,n,Ds,ms,tag,tms='4,2']=process.argv;process.chdir(__dirname);
const S='/tmp/claude-0/s/832148506583/scratchpad/k/'+tag,N='/home/user/n11/node_modules/node/bin/node';
const seen=new Set,L=fs.readFileSync(lf,'utf8').trim().split('\n').filter(x=>/^\d/.test(x)).sort((a,b)=>parseFloat(a)-parseFloat(b)).filter(x=>{const c=x.split('\t'),k=[c[7],c[9],c[2],c[3],c[5]].join();return seen.has(k)?0:seen.add(k)}).slice(0,+n);
const isl=c=>/[A-Za-z$_]/.test(String.fromCharCode(c));let tried=0;
for(const line of L){const f=line.split('\t'),short=f.slice(0,6).join(' ');execFileSync('node',['mk13.js',line,S+'.js']);const o=spawnSync(N,['trace7.js',S+'.js.canon.js',S+'.bin']);if(o.status){console.log('trace failed',short);continue}
 const E=new Float64Array(new Uint8Array(fs.readFileSync(S+'.bin')).buffer);
 for(const D of Ds.split(' ')){const res=[];execFileSync('node',['mk13.js',line,S+'.js',D]);const T=fs.readFileSync(S+'.js','utf8'),code=Buffer.byteLength(T)-4;let msg='';
  for(const tm of (f[11]&&tms=='auto'?[f[11].match(/\d+/)[0]]:tms=='auto'?['4','2']:tms.split(','))){const cur=fs.statSync('../best.js').size,lim=cur-code;const TT=f[3],M=+f[4];
   const p=spawnSync('./ansg',[S+'.bin',TT,f[4],D,'*/,?,?,?',tm,f[2],ms,'0'],{maxBuffer:1e9,timeout:240e3,env:{...process.env,LIM:''+lim}});tried++;const l=p.stdout.toString().split('\n');const m=(p.stderr.toString().match(/tail matches (\d+)/)||[])[1];msg+=` tm${tm}(${m||0}):${l[0].slice(0,12)}`;
   if(!/^\d/.test(l[0]))continue;const pay=l[1].trim().split(' ').map(Number);const s=String.fromCharCode(...pay);if(s.includes('*/')){msg+='!*/';continue}
   // recover the identifier letters by forward simulation
   const hd=[...f[2]].map(c=>c.charCodeAt(0)),txt=[...hd,...pay,42,47,44,-1,44,-1,44,-1];const hv=f[2].slice(1,-2).split(',');let names=null;
   const sim=(i,X,h,k,r,got)=>{for(;;){if(i*3>=E.length){names=got;return true}const t=E[3*i],b=E[3*i+1],nn=E[3*i+2];
     while(r<nn&&!(X>+TT)){h=-h/+D|0;if(!h){if(k>=txt.length)return false;const c=txt[k];if(c<0){for(let q=36;q<123;q++)if(isl(q)&&!got.includes(q)&&!hd.includes(q)&&sim(i,X*M+q,q,k+1,r+1,[...got,q]))return true;return false}h=c;k++}X=X*M+h;r++}
     const bb=X%t<1;if(+bb!==b)return false;X=X*!bb-X/t^-bb;i++;r=0}};
   if(!sim(0,0,0,0,0,[])){msg+='!sim';continue}
   const nm=names.map(c=>String.fromCharCode(c));const L2=[...f];execFileSync('node',['mk13.js',line,S+'.n.js',D,nm.join('')]);
   const q=fs.readFileSync(S+'.n.js','utf8').replace('DATA',()=>s);fs.writeFileSync(S+'.out.js',q);const sz=Buffer.byteLength(q);let ok=true;for(const e of[N,'node']){const v=spawnSync(e,['../verifier.js','../pokemon.txt',S+'.out.js']);if(!/Verified/.test(v.stderr+''+v.stdout))ok=false}
   msg+=` => ${sz} ${ok?'ok':'BAD'} [${nm}]`;if(ok&&sz<fs.statSync('../best.js').size){fs.copyFileSync(S+'.out.js','../best.js');fs.writeFileSync('../best.line',line+' D'+D+' tm'+tm+'\n');msg+=' NEW BEST'}}
  console.log(short,'D'+D+msg)}}
console.log('done tried',tried);
