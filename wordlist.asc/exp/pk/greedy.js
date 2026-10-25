// greedy context addition: node greedy.js base.tmpl.js cands.json thresh outprefix
const fs=require('fs'),{execFile}=require('child_process');
let base=fs.readFileSync(process.argv[2],'utf8');const C=JSON.parse(fs.readFileSync(process.argv[3],'utf8'));const TH=+process.argv[4];const OUT=process.argv[5];
const run=f=>new Promise(res=>execFile('node',['--max-old-space-size=4000',__dirname+'/../../build/lib.js',f],(e,so)=>{const m=/ideal7 (\d+) code (\d+)/.exec(so);res(m?+m[1]:1e9)}));
const mk=(b,k)=>{const n=+b.match(/j=(\d+);j--/)[1];let t;
 if(k[0]=='a')t=b.replace("].map(c=>c+'^'+l)",","+C[k]+"].map(c=>c+'^'+l)");
 else if(k[0]=='s')t=b.replace(/\]\)\)=>\{if\(/,","+C[k]+"]))=>{if(");
 else t=b.replace("].map((c,j)=>A(j+c))",","+C[k]+"].map((c,j)=>A(j+c))");
 if(k[0]!='s')t=t.replace(/j=\d+;j--/g,'j='+(n+1)+';j--');if(t==b)throw k;return t;};
async function pool(items,f){const r=[];let i=0;await Promise.all([0,1,2].map(async()=>{while(i<items.length){const k=i++;r[k]=await f(items[k]);}}));return r;}
(async()=>{let cur=await run(process.argv[2]);console.log('start',cur);let keys=Object.keys(C);let round=0;
 while(keys.length){round++;
  const res=await pool(keys,async k=>{const f=OUT+'_'+k+'.tmpl.js';fs.writeFileSync(f,mk(base,k));const v=await run(f);fs.unlinkSync(f);return v;});
  const order=keys.map((k,i)=>[k,res[i]]).sort((a,b)=>a[1]-b[1]);console.log(order.map(([k,v])=>k+':'+(v-cur)).join(' '));
  const [bk,bv]=order[0];if(cur-bv<TH){console.log('stop');break;}
  base=mk(base,bk);cur=bv;fs.writeFileSync(OUT+'_r'+round+'.tmpl.js',base);console.log('ADD',bk,cur,'->',OUT+'_r'+round+'.tmpl.js');
  keys=order.filter(([k,v])=>k!=bk&&v-cur<60).map(([k])=>k);}
})();
