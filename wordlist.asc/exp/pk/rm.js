// generate removal variants of t5-like template; prints "name<TAB>file" lines
const fs=require('fs');const base=fs.readFileSync(process.argv[2],'utf8');const out=process.argv[3];
const m=base.match(/H=H\|\|\[\.\.\.\[\.\.\.'(\d+)'\]\.map\(j=>s\.slice\(-j\)\),\.\.\.\[(.*?)\]\.map\(c=>c\+'\^'\+l\),(.*?)\]\.map\(\(c,j\)=>A\(j\+c\)\),\[(.*?)\]\)\)=>/);
if(!m)throw 'nomatch';
const split=s=>{const r=[];let d=0,cur='';let q=0;for(const ch of s){if(ch=="\x27")q^=1;if(q){cur+=ch;continue;}if('([{'.includes(ch))d++;if(')]}'.includes(ch))d--;if(ch==','&&d==0){r.push(cur);cur='';}else cur+=ch;}r.push(cur);return r;};
const [ord,l1,l2,sel]=[m[1],split(m[2]),split(m[3]),split(m[4])];
const nctx=ord.length+l1.length+l2.length;
const mk=(o,a,b,s,n)=>base.replace(m[0],`H=H||[...[...'${o}'].map(j=>s.slice(-j)),...[${a.join(',')}].map(c=>c+'^'+l),${b.join(',')}].map((c,j)=>A(j+c)),[${s.join(',')}]))=>`).replace(/j=\d+;j--/g,`j=${n+1};j--`);
const V=[];
for(const d of ord)V.push(['ro'+d,mk(ord.replace(d,''),l1,l2,sel,nctx-1)]);
l1.forEach((x,i)=>!x.startsWith("D=")&&V.push(['ra'+i,mk(ord,l1.filter((_,k)=>k!=i),l2,sel,nctx-1)]));
l2.forEach((x,i)=>V.push(['rb'+i,mk(ord,l1,l2.filter((_,k)=>k!=i),sel,nctx-1)]));
sel.forEach((x,i)=>V.push(['rs'+i,mk(ord,l1,l2,sel.filter((_,k)=>k!=i),nctx)]));
for(const [n,t] of V){fs.writeFileSync(out+n+'.tmpl.js',t);console.log(n);}
console.error(l1,l2,sel);
