// node fopt.js q.json TH out.json -- coordinate descent (singles, then pairs) of the levels on the exact float info
const fs=require('fs'),f=require('./fenc.js');
const th=process.argv[3]||'3e5',alpha=process.argv[5]||'_oeaiusrylhtnpgwcmkbdqvjfzx';const tmpl=f.TMPL(th,alpha);const info=f.info;
let q=JSON.parse(fs.readFileSync(process.argv[2],'utf8'));const keys=Object.keys(q);
const ev=q=>info(f.trace(tmpl,q));let cur=ev(q);console.log('start',cur.toFixed(3));
for(let pass=0;pass<6;pass++){let imp=0;
  for(const k of keys)for(let m=0;m<8;m++){if(m==q[k])continue;const qq={...q,[k]:m};const c=ev(qq);if(c<cur-1e-9){cur=c;q=qq;imp=1;}}
  console.log('pass',pass,cur.toFixed(3));if(!imp)break;}
// pairs (+-1)
for(let pass=0;pass<2;pass++){let imp=0;
  for(let a=0;a<keys.length;a++)for(let b=a+1;b<keys.length;b++)for(const da of[-1,1])for(const db of[-1,1]){
    const ma=q[keys[a]]+da,mb=q[keys[b]]+db;if(ma<0||ma>7||mb<0||mb>7)continue;const qq={...q,[keys[a]]:ma,[keys[b]]:mb};const c=ev(qq);if(c<cur-1e-9){cur=c;q=qq;imp=1;}}
  console.log('pair pass',pass,cur.toFixed(3));if(!imp)break;}
fs.writeFileSync(process.argv[4],JSON.stringify(q));
