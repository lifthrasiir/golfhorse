// Local search over the order of the movable block (M lines after the I= line) and the data lines.
// Real-model version of osearch.js (in-process trace, ~0.3 s/eval). usage: node exp/osearch_r.js in.js M iters out.js [seed]
const fs=require('fs');const {trace}=require('../build/lib3.js');const TM=fs.readFileSync(process.env.TM||__dirname+'/a3.tmpl.js','utf8');const cost=s=>trace(TM,s).ideal/Math.log2(141);
const [,,inf,Ms,its,outf,seed='1']=process.argv;const M=+Ms;
let rs=+seed;const rnd=()=>(rs=Math.imul(rs^rs>>>15,0x2c1b3c6d)+0x6d2b79f5>>>0,(rs>>>0)/4294967296);
const src=fs.readFileSync(inf,'utf8');const ci=src.indexOf('console.log(`'),cj=src.lastIndexOf('`)');
const code=src.slice(0,ci).replace(/\n$/,'').split('\n'),data=src.slice(ci+13,cj).split('\n'),tail=src.slice(cj+2);
const top=code.indexOf('I=R(300).filter(P)');
let blk=code.slice(top+1,top+1+M),dat=data.slice();
const build=(b,d)=>[...code.slice(0,top+1),...b,...code.slice(top+1+M)].join('\n')+'\nconsole.log(`'+d.join('\n')+'`)'+tail;
let best=cost(build(blk,dat));console.log('start',best.toFixed(1));
for(let it=0;it<+its;it++){
  let b=blk,d=dat;const r=rnd();
  const mv=(a)=>{a=a.slice();const i=rnd()*a.length|0,j=rnd()*a.length|0;const [x]=a.splice(i,1);a.splice(j,0,x);return a};
  const sw=(a)=>{a=a.slice();const i=rnd()*a.length|0,j=rnd()*a.length|0;[a[i],a[j]]=[a[j],a[i]];return a};
  const seg=(a)=>{a=a.slice();const i=rnd()*a.length|0,l=1+(rnd()*8|0),j=rnd()*(a.length-l)|0;const s=a.splice(i,l);a.splice(j,0,...s);return a};
  if(r<.4)b=mv(b);else if(r<.65)b=sw(b);else if(r<.85)b=seg(b);else d=r<.93?mv(d):sw(d);
  const c=cost(build(b,d));
  if(c<best-1e-9){best=c;blk=b;dat=d}
  if(it%100==0)fs.writeFileSync(outf,build(blk,dat));if(it%100==0)console.log(it,best.toFixed(1));
}
fs.writeFileSync(outf,build(blk,dat));console.log('final',best.toFixed(1));
