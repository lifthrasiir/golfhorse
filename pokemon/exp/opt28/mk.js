// mk29.js "HIT line" out.js [out.tmpl.js] : exact JS build of a head-matched entry
const fs=require('fs');const {traceTmpl,encode,pk142,renameIds}=require('./tail.js');
const [,tot,head,th,or,tl,names,ctx,,alpha]=process.argv[2].split('\t');const hk=head.length,B=142;
const cm={'~':'~L',u:'u-20','-':'-L','1':'t=1'};const cl=ctx.split(',').filter(Boolean).map(x=>cm[x]||x).join();
let t=fs.readFileSync(__dirname+'/base.tmpl.js','utf8').trim().replace(/"_[^"]{30,}"/,JSON.stringify(alpha)).replace('[0,2,~L,t=1,u-20,-L,3]','['+cl+']').replace(/R<\de\d/,'R<'+String(+th).replace(/0+$/,z=>'e'+z.length)).replace(/\+\+t\|\d/,'++t|'+or);
const tr=traceTmpl(t),{dg,D,R}=encode(tr.EV,+th,+or,1);
t=t.replace('R=i=3;','R=i=1;').replace('(/*DATA*/s,L,u,l=-1,',{5:'(s,L/*DATA*/,u,l=-1,',6:'(s,L,/*DATA*/u,l=-1,',7:'(s,L,u/*DATA*/,l=-1,',8:'(s,L,u,/*DATA*/l=-1,',9:'(s,L,u,l/*DATA*/=-1,'}[hk]);
// rename: s,L,u,l follow the head; the free names of the tail follow `names`; displaced names are swapped
const want=[['s','$']];if(hk>=5)want.push(['L',head[2]]);if(hk>=7)want.push(['u',head[4]]);if(hk>=9)want.push(['l',head[6]]);
const order={5:'ulDK',6:'ulDK',7:'lDK',8:'lDK',9:'DK'}[hk];[...(names==='-'?'':names)].forEach((n,q)=>want.push([order[q],n]));
const map={};for(const[a,b]of want)map[a]=b;const used=new Set(t.replace(/"[^"]*"/g,'').match(/(?<![.\w$])[A-Za-z_$](?![\w$])/g));
const taken=new Set(want.map(x=>x[1])),freeN=[...want.map(x=>x[0]),...'NMPQSTUVWYZ'].filter(n=>!taken.has(n)&&(map[n]||!used.has(n)));
for(const n of used)if(!map[n]&&taken.has(n))map[n]=freeN.shift();
t=renameIds(t,map);
// shorter decision tail (same arithmetic, -3 B); if a payload has a decision with X===y the self-check below fails: use 0*(X-=y) for !(X-=y)
t=t.replace(/c\[\+b\]-=~b,R=\(b=X<\(y=(R\/\+\+t\|\d)\)\)\?y:\(X-=y,R-y\)\)\|b\)/,'c[b=X<y|0]-=~b,R-=y=$1)|b?R=y:!(X-=y))');
const at=t.indexOf('DATA'),fs0=t.indexOf('F=')+2;const dig=s=>[...s].map(c=>c.charCodeAt()+14);
const hd=dig(t.slice(fs0+1,at)),td=dig(t.slice(at+4,at+4+ +tl));
let low=0n,M=1n,T=0n;for(let k=D-td.length;k<D;k++){low=low*142n+BigInt(dg[k]);M*=142n}for(const x of td)T=T*142n+BigInt(x);
let ca=((T-low)%M+M)%M;if(ca>=BigInt(R))throw 'tail not in range';const d=dg.slice();for(let i=D-1;ca>0n;i--){const s=BigInt(d[i])+ca;d[i]=Number(s%142n);ca=s/142n}
hd.forEach((x,i)=>{if(d[i]!==x)throw 'head mismatch '+i+' '+d[i]+' '+x});
const s=pk142(d.subarray(hk),D-hk-td.length);if(s==null||s.includes('*/')||/[*\/]$/.test(s))throw 'pack';
const p=t.replace('DATA',()=>s);const out=[];new Function('console',p)({log:x=>out.push(x)});const W=fs.readFileSync(__dirname+'/../../pokemon.txt','utf8').split('\n').filter(Boolean);
if(out.length!==W.length||[...out].sort().join()!==[...W].sort().join())throw 'self-check '+out.length;
if(Buffer.from(p).toString()!==p)throw 'utf8';fs.writeFileSync(process.argv[3],p);if(process.argv[4])fs.writeFileSync(process.argv[4],t);console.log('OK',Buffer.byteLength(p),'predicted',tot,'ideal',tr.ideal.toFixed(3));
