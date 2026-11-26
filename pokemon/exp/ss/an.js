// analysis: dump with rich keys, then refit under groupings
const fs=require('fs');const S=require('./sb.js');
const RICH=process.env.RICH||'[K[0],L,j]';
let t=fs.readFileSync(process.argv[2],'utf8').replace(S.KEY,'F[m='+RICH+']=F[m]||');
const P=S.parse(t);const D=S.dump(P);
const info=D.keys.map(k=>k.split(','));
function fit(g,o={}){
  const gid=new Map();const map=info.map(a=>{const s=g(...a)+'';if(!gid.has(s))gid.set(s,gid.size);return gid.get(s)});
  const rows=D.rows.map(r=>{const o=[];for(let i=0;i<r.length;i+=2)o.push(map[r[i]],r[i+1]);return o});
  return S.optimize({rows,keys:[...gid.keys()]},P,{iters:o.iters||300,full:1,passes:o.passes||4});}
module.exports={fit,info,D,P};
function fitm(gs,o={}){ // gs: list of grouping fns; weight = sum over groups
  const gid=new Map();const maps=gs.map((g,gi)=>info.map(a=>{const s=gi+':'+g(...a);if(!gid.has(s))gid.set(s,gid.size);return gid.get(s)}));
  const rows=D.rows.map(r=>{const o=[];for(let i=0;i<r.length;i+=2)for(const m of maps)o.push(m[r[i]],r[i+1]);return o});
  return S.optimize({rows,keys:[...gid.keys()]},P,{iters:o.iters||300,full:1,passes:o.passes||4});}
module.exports.fitm=fitm;
