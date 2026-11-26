// alphabet order local search (swaps at distance 1..D): node ord.js base.tmpl.js D
const fs=require('fs'),{execFile}=require('child_process');
let base=fs.readFileSync(process.argv[2],'utf8');const DMAX=+process.argv[3]||1;
const ORD0=base.match(/'([a-z]{26})'/)[1];
const run=o=>new Promise(res=>{const f=__dirname+'/var/ord_'+o+'.tmpl.js';fs.writeFileSync(f,base.replace(ORD0,o));
 execFile('node',['--max-old-space-size=4000',__dirname+'/lib.js',f],(e,so)=>{fs.unlinkSync(f);const m=/ideal144 (\d+)/.exec(so);res(m?+m[1]:1e9)})});
async function pool(items,f){const r=[];let i=0;await Promise.all([0,1,2,3].map(async()=>{while(i<items.length){const k=i++;r[k]=await f(items[k]);}}));return r;}
(async()=>{let cur=ORD0,best=await run(cur);console.log('start',cur,best);
 for(;;){const cands=[];for(let d=1;d<=DMAX;d++)for(let i=0;i+d<26;i++){const a=[...cur];[a[i],a[i+d]]=[a[i+d],a[i]];cands.push(a.join(''));}
  const rs=await pool(cands,run);let k=rs.indexOf(Math.min(...rs));
  console.log(cands.map((c,i)=>[c,rs[i]]).sort((a,b)=>a[1]-b[1]).slice(0,5).map(x=>x.join(':')).join(' '));
  if(rs[k]>=best){console.log('final',cur,best);break;}cur=cands[k];best=rs[k];console.log('IMP',cur,best);fs.writeFileSync(__dirname+'/ord_best.tmpl.js',base.replace(ORD0,cur));}
})();
