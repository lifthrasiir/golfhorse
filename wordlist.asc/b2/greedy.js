// greedy addition: node b2/greedy.js base.tmpl.js cands.json outprefix [P] [TH]
// cands: {name: [kind, expr]}, kind: sel (mixer selector) | ctx (plain context) | ctxl (context ^l group)
const fs=require('fs'),{execFile}=require('child_process');
let base=fs.readFileSync(process.argv[2],'utf8');const C=JSON.parse(fs.readFileSync(process.argv[3],'utf8'));
const OUT=process.argv[4],P=+(process.argv[5]||3),TH=+(process.argv[6]||15);
const run=f=>new Promise(res=>execFile('node',['--max-old-space-size=6000',__dirname+'/lib.js',f],(e,so)=>{const m=/ideal144 (\d+) code (\d+)/.exec(so);res(m?+m[1]:1e9)}));
const mk=(b,k)=>{const [kind,ex]=C[k];let t;
 if(kind=='sel'){const i=b.indexOf(']),e=s&&q(');if(i<0)throw 'sel';t=b.slice(0,i)+','+ex+b.slice(i);}
 else{ if(kind=='ctxl')t=b.replace("].map(c=>c+'^'+l)",","+ex+"].map(c=>c+'^'+l)");
  else t=b.replace("].map((c,j)=>A(j+c))",","+ex+"].map((c,j)=>A(j+c))");
  const n=+t.match(/j=(\d+);j--/)[1];t=t.replace(/j=\d+;j--/g,'j='+(n+1)+';j--').replace(/v\[(\d+)\]/g,(m,x)=>x==n?'v['+(n+1)+']':m);}
 if(t==b)throw k;return t;};
async function pool(items,f){const r=[];let i=0;await Promise.all([...Array(P)].map(async()=>{while(i<items.length){const k=i++;r[k]=await f(items[k]);}}));return r;}
(async()=>{let cur=await run(process.argv[2]);console.log('start',cur);let keys=Object.keys(C);let round=0;
 while(keys.length){round++;
  const res=await pool(keys,async k=>{const f=OUT+'_'+k+'.tmpl.js';fs.writeFileSync(f,mk(base,k));const v=await run(f);fs.unlinkSync(f);return v;});
  const order=keys.map((k,i)=>[k,res[i]]).sort((a,b)=>a[1]-b[1]);console.log(order.map(([k,v])=>k+':'+(v-cur)).join(' '));
  const [bk,bv]=order[0];if(cur-bv<TH){console.log("stop");break;}const old=cur;
  base=mk(base,bk);cur=bv;fs.writeFileSync(OUT+'_r'+round+'.tmpl.js',base);fs.writeFileSync(OUT+'_best.tmpl.js',base);console.log('ADD',bk,cur,'->',OUT+'_r'+round+'.tmpl.js');
  keys=order.filter(([k,v])=>k!=bk&&v-old<0).map(([k])=>k);}
})();
