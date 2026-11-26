// Order search over the independent block (lines after `I=R(300).filter(P)` up to `L(31,r=`) and the data lines,
// with the block's term counts delta-coded through the global A: `S(A+=d,` / `S(A-=d,`.
// usage: TM=tmpl node b3/osd.js in.js iters out.js seed   (in.js may be plain or already delta-coded)
const fs=require('fs');const {trace}=require('../build/lib3.js');const TM=fs.readFileSync(process.env.TM||__dirname+'/a6.tmpl.js','utf8');
const cost=s=>trace(TM,s).ideal/Math.log2(141);
const [,,inf,its,outf,seed='1']=process.argv;let rs=+seed;const rnd=()=>(rs=Math.imul(rs^rs>>>15,0x2c1b3c6d)+0x6d2b79f5>>>0,(rs>>>0)/4294967296);
const src=fs.readFileSync(inf,'utf8');const ci=src.indexOf('console.log(`'),cj=src.lastIndexOf('`)');
let code=src.slice(0,ci).replace(/\n$/,'').split('\n');const data=src.slice(ci+13,cj).split('\n'),tail=src.slice(cj+2);
const top=code.indexOf('I=R(300).filter(P)');let a=top+1;if(code[a]=='A=0')a++;
const end=code.findIndex(l=>l.startsWith('L(31,r='));
// parse block to absolute k
let K=0;let blk=code.slice(a,end).map(l=>{let m=l.match(/^([STFL])\(A([+-]=)(\d+),(.*)$/);if(m){K=m[2]=='+='?K+ +m[3]:K-m[3];return [m[1],K,m[4]]}
  m=l.match(/^([STFL])\((\d+),(.*)$/);if(!m)throw 'unparsable '+l;return [m[1],+m[2],m[3]]});
const pre=code.slice(0,top+1),post=code.slice(end);
const emit=b=>{let P=0;return b.map(([f,k,r])=>{const d=k-P;P=k;return f+'(A'+(d<0?'-='+-d:'+='+d)+','+r})};
const build=(b,d)=>[...pre,'A=0',...emit(b),...post].join('\n')+'\nconsole.log(`'+d.join('\n')+'`)'+tail;
let dat=data.slice();let best=cost(build(blk,dat));console.log('start',best.toFixed(1));
const mv=a=>{a=a.slice();const i=rnd()*a.length|0,j=rnd()*a.length|0;const [x]=a.splice(i,1);a.splice(j,0,x);return a};
const sw=a=>{a=a.slice();const i=rnd()*a.length|0,j=rnd()*a.length|0;[a[i],a[j]]=[a[j],a[i]];return a};
const seg=a=>{a=a.slice();const i=rnd()*a.length|0,l=1+(rnd()*8|0),j=rnd()*(a.length-l)|0;const s=a.splice(i,l);a.splice(j,0,...s);return a};
const rev=a=>{a=a.slice();const i=rnd()*a.length|0,l=2+(rnd()*10|0);a.splice(i,l,...a.slice(i,i+l).reverse());return a};
for(let it=0;it<+its;it++){let b=blk,d=dat;const r=rnd();
  if(r<.35)b=mv(b);else if(r<.55)b=sw(b);else if(r<.75)b=seg(b);else if(r<.88)b=rev(b);else d=r<.94?mv(d):sw(d);
  const c=cost(build(b,d));if(c<best-1e-9){best=c;blk=b;dat=d;fs.writeFileSync(outf,build(blk,dat));console.log(it,best.toFixed(1))}}
fs.writeFileSync(outf,build(blk,dat));console.log('final',best.toFixed(1));
