// Maps each line of oeis.txt to its OEIS entry (exp/meta/<line>.json → exp/ids.json).
const fs=require('fs');
const L=fs.readFileSync(__dirname+'/../oeis.txt','utf8').trim().split('\n');
const out=L.map((d,i)=>{
  let r=[];try{r=JSON.parse(fs.readFileSync(`${__dirname}/meta/${i+1}.json`,'utf8'))||[]}catch(e){}
  const m=r.filter(e=>e&&e.data&&(e.data.startsWith(d)||d.startsWith(e.data)));
  const e=m.find(e=>e.data==d)||m[0];
  return e?{line:i+1,a:'A'+String(e.number).padStart(6,'0'),off:+e.offset.split(',')[0],exact:e.data==d,n:d.split(',').length,name:e.name,formula:e.formula||[],program:e.program||[]}:{line:i+1,a:null,n:d.split(',').length};
});
fs.writeFileSync(__dirname+'/ids.json',JSON.stringify(out,null,1));
for(const o of out)console.log(o.line,o.a,o.off,o.n,(o.name||'').slice(0,80));
