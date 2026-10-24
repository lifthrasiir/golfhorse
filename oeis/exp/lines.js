// per-line packed cost with the current best harness model
const {costs}=require("./cm.js");const T=require("fs").readFileSync(process.argv[2],"utf8");
const sl=(s,i,j)=>s.slice(Math.max(0,i-j),i);const ls=(s,i)=>s.lastIndexOf("\n",i-1)+1;
const c=costs(T,{lim:30,ctx:(s,i)=>[...[0,1,2,3,4,5].map(j=>j+sl(s,i,j)),"l"+s.slice(ls(s,i),Math.min(ls(s,i)+2,i))+"|"+sl(s,i,1)]});
let i=0,tot=0;for(const l of T.split("\n")){let b=0;for(let j=0;j<=l.length;j++)b+=c[i+j]||0;i+=l.length+1;tot+=b;console.log((b/7).toFixed(1).padStart(7),l.slice(0,110))}
console.error("total",(tot/7).toFixed(1));
