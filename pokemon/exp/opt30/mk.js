// node mk.js "line"|linefile out.js [out.tmpl.js] : build an entry from one search line (tl/tv/h13 output), verify, keep the smallest.
// env: D="142 144" divisors, TM="5,4,3,2" fixed tail digits, MS=states kept (default 2000), V8=path of a V8 7.0 node (default: this node)
// Needs ./ansg: g++ -O3 -march=native -std=c++17 -o ansg ansg.cpp
const fs=require('fs'),os=require('os'),path=require('path'),{spawnSync,execFileSync}=require('child_process');
const [,,arg,out,tout]=process.argv,{D='142',TM='5,4,3,2',MS='2000',V8=process.execPath}=process.env,here=__dirname;
const line=(fs.existsSync(arg)?fs.readFileSync(arg,'utf8'):arg).split('\n')[0],f=line.split('\t');
const S=path.join(fs.mkdtempSync(path.join(os.tmpdir(),'mk30-')),'x');const J=(...a)=>execFileSync(process.execPath,[path.join(here,'tmpl.js'),...a]);
const isl=c=>/[A-Za-z$_]/.test(String.fromCharCode(c));let best=1e9;
J(line,S+'.js');console.log(execFileSync(V8,[path.join(here,'trace.js'),S+'.js.canon.js',S+'.bin'])+'');
const E=new Float64Array(new Uint8Array(fs.readFileSync(S+'.bin')).buffer),TT=+f[3],M=+f[4];
for(const d of D.split(' '))for(const tm of TM.split(',')){
  // free identifiers ('?') in the text after the payload, `*/,?,?,?`: its first tm characters are also the last digits
  const p=spawnSync(path.join(here,'ansg'),[S+'.bin',f[3],f[4],d,'*/,?,?,?',tm,f[2],MS,'0'],{maxBuffer:1e9}),l=(p.stdout+'').split('\n');
  if(!/^\d/.test(l[0])){console.log('D',d,'tail',tm,l[0]||p.error);continue}
  const pay=l[1].trim().split(' ').map(Number),s=String.fromCharCode(...pay);if(s.includes('*/')){console.log('payload contains */');continue}
  // recover the identifier letters by forward decoding
  const hd=[...f[2]].map(c=>c.charCodeAt(0)),txt=[...hd,...pay,42,47,44,-1,44,-1,44,-1];let names;
  const sim=(i,X,h,k,r,got)=>{for(;;){if(i*3>=E.length){names=got;return true}const t=E[3*i],b=E[3*i+1],n=E[3*i+2];
    while(r<n&&!(X>TT)){h=-h/+d|0;if(!h){if(k>=txt.length)return false;const c=txt[k];if(c<0){for(let q=36;q<123;q++)if(isl(q)&&!got.includes(q)&&!hd.includes(q)&&sim(i,X*M+q,q,k+1,r+1,[...got,q]))return true;return false}h=c;k++}X=X*M+h;r++}
    const bb=X%t<1;if(+bb!==b)return false;X=X*!bb-X/t^-bb;i++;r=0}};
  if(!sim(0,0,0,0,0,[])){console.log('forward check failed');continue}
  J(line,S+'.n.js',d,String.fromCharCode(...names));const T=fs.readFileSync(S+'.n.js','utf8'),q=T.replace('DATA',()=>s),n=Buffer.byteLength(q);
  if(Buffer.from(q)+''!==q)throw 'utf8';fs.writeFileSync(S+'.o.js',q);
  const ok=[V8,process.execPath].every(v=>/Verified/.test(spawnSync(v,[path.join(here,'../../verifier.js'),path.join(here,'../../pokemon.txt'),S+'.o.js']).stderr+''));
  console.log('D',d,'tail',tm,'bytes',n,'code',Buffer.byteLength(T)-4,ok?'verified':'BAD');if(ok&&n<best){best=n;fs.copyFileSync(S+'.o.js',out);if(tout)fs.writeFileSync(tout,T)}}
fs.rmSync?fs.rmSync(path.dirname(S),{recursive:true}):0;if(best==1e9)process.exit(1);
