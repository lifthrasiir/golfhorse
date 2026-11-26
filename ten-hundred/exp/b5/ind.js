// dump (setId, n0, n1) per input per decision, then test alternative input functions with static fitted weights
const {parse,cost}=require('../../build/sb.js');const fs=require('fs');const {W}=require('../bits2.js');
const P=parse(fs.readFileSync(process.argv[2],'utf8'));
const KEY=/F\[m=(.*?)\]=F\[m\]\|\|/;const RN=require('../../build/sb.js').RN,WR=require('../../build/sb.js').WR,DEC=require('../../build/sb.js').DEC;
const ke=P.tmpl.match(KEY)[1];
let t=P.tmpl.replace(RN,'0').replace(KEY,m=>'LOG(c,'+ke+',j),'+m).replace(WR,'(1e-9)').replace(DEC,'(b=!!T[I++],END())');
const rows=[],kid=new Map();let cur=[];
const LOG=(c,m,j)=>{m=m+'';let id=kid.get(m);if(id===undefined)kid.set(m,id=kid.size);cur.push([id,c[0],c[1],j])};
new Function('T','LOG','END','console','var I=0;'+t)(P.bits,LOG,()=>{rows.push(cur);cur=[]},{log:()=>{}});
const nk=kid.size,bits=P.bits;
function fit(X){ // X[n] = [[id,st],...]; adam fit + 3-bit quantised CD like sb
  const D={rows:X.map(r=>r.flat()),keys:[...Array(nk)]};const w=new Float64Array(nk).fill(.2),m=new Float64Array(nk),v=new Float64Array(nk);
  for(let it=1;it<=300;it++){const g=new Float64Array(nk);for(let n=0;n<D.rows.length;n++){const r=D.rows[n];let dot=0;for(let i=0;i<r.length;i+=2)dot+=w[r[i]]*r[i+1];const d=1/(1+Math.exp(-dot))-bits[n];for(let i=0;i<r.length;i+=2)g[r[i]]+=d*r[i+1]}
    for(let k=0;k<nk;k++){m[k]=.9*m[k]+.1*g[k];v[k]=.999*v[k]+.001*g[k]*g[k];w[k]-=.01*(m[k]/(1-.9**it))/(Math.sqrt(v[k]/(1-.999**it))+1e-8)}}
  return cost(D,P,w)}
// direct (sanity)
const dir=rows.map(r=>r.map(([id,a,b])=>[id,Math.log(b/a)]));console.log('direct cont',fit(dir).toFixed(1));
// indirect: z=table[key(id,state)] adaptive counts [p0,p1] inc d ; state = f(a,b)
function ind(stf,p0,p1,d,mix){const T=new Map();const X=rows.map((r,n)=>{const out=r.map(([id,a,b,j])=>{const k=id+'|'+stf(a,b,j);let z=T.get(k);if(!z)T.set(k,z=[p0,p1]);return [id,Math.log(z[1]/z[0]),z,a,b]});
   for(const o of out){o[2][bits[n]]+=d}return out.map(o=>mix?[o[0],o[1]+mix*Math.log(o[4]/o[3])]:[o[0],o[1]])});return fit(X)}
const cap=k=>(a,b)=>Math.min((a-3)/6,k)+','+Math.min((b-1)/6,k);
for(const [nm,f] of [['raw',(a,b)=>a+','+b],['cap3',cap(3)],['cap6',cap(6)],['cap10',cap(10)],['log2',(a,b)=>Math.round(Math.log2(a/b)*2)],['log1',(a,b)=>Math.round(Math.log2(a/b))]])
  for(const [p0,p1,d] of [[3,1,6],[2,1,3],[1,1,2]])console.log(nm,p0,p1,d,ind(f,p0,p1,d).toFixed(1));
