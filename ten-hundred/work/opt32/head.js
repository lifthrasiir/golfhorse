// cost of letting the source chars before the payload act as leading digits (R=i=k)
const R=__dirname+'/../../';const b6=require(R+'build/build6.js');
const SET=b6.SET,PRE=new Set();for(const w of b6.WORDS)for(let i=0;i<=w.length;i++)PRE.add(w.slice(0,i));
const AL=process.env.AL||'_oeaiusrylhtnpgwcmkbdqvjfzx';const LB=Math.log(142);
function dump(ord,str){
 const rows=[],raw=[],bits=[],keys=[],kid=new Map();let cur=[];
 const src=`F=D=>[${ord}].flatMap(j=>[${str}].map(v=>(c=F[c=v.slice(-j)+j+D]=F[c]||[z,z/3],LOG(c[0]/c[1],[D<0,j,v<$,!A[j]]),c))).map(c=>c[+b]+=z,b=BIT(D,$,l))|b;for([$,A,z]of Q=[["","1",8]])for(l=-1;F(++l)?F(~l>>3,l?Q.push([$+"${AL}"[l],A+ +(l>5),z*2]):0):1;);`;
 new Function('LOG','BIT','var F,$,A,z,Q,l,c,b;'+src)((x,k)=>{k+='';let id=kid.get(k);if(id===undefined){kid.set(k,id=keys.length);keys.push(k)}cur.push(id,-Math.log(x))},(D,$,l)=>{let b;if(D>=0)b=D?PRE.has($+AL[D]):SET.has($);else{b=false;for(let k=l+1;k<=26;k++)if(PRE.has($+AL[k])){b=true;break}}bits.push(+b);const m=new Map();for(let i=0;i<cur.length;i+=2)m.set(cur[i],(m.get(cur[i])||0)+cur[i+1]);rows.push([].concat(...m));if(raw.length<60)raw.push(cur);cur=[];return b});
 return{rows,raw,bits,keys};}
const perms=a=>a.length<2?[a]:a.flatMap((x,i)=>perms([...a.slice(0,i),...a.slice(i+1)]).map(p=>[x,...p]));
const LV={up:[...Array(8)].map((_,m)=>m/7-.5),dn:[...Array(8)].map((_,m)=>.5-m/7)};
const base=dump('6,1,2,3','$,A'),wc=b6.fitCont(base,base.bits,400);
const near=(L,x)=>L.reduce((b,y,i)=>Math.abs(y-x)<Math.abs(L[b]-x)?i:b,0);
const Q0={};for(const s in LV){const q=Array.from(wc,x=>near(LV[s],x));const c=b6.quantCD(base,base.bits,LV[s],q,new Set(),true);Q0[s]=Object.fromEntries(base.keys.map((k,i)=>[k,q[i]]));console.log(s,'base ideal',(c+base.keys.length*Math.log(8)/LB).toFixed(3))}
module.exports={dump,LV,Q0,perms,b6,LB};
function lead(d,L,lo,hi,emit){ // walk while the interval is a strict subset
 const seen={};
 (function go(n,p,lo,hi,waste,fx){
  if(lo<=1e-12&&hi>=1-1e-12)return emit({fx,waste,n});
  if(n>45||waste>1.2)return;
  const r=d.raw[n];
  for(;p<r.length;p+=2)if(!(r[p] in fx)){
   for(let m=Math.floor(lo*8);m<8&&m/8<hi;m++){const a=Math.max(0,lo*8-m),b=Math.min(1,hi*8-m);if(b<=a)continue;go(n,p+2,a,b,waste+Math.log((hi-lo)*8/(b-a))/LB,{...fx,[r[p]]:m})}return}
  let z=0;for(let i=0;i<r.length;i+=2)z+=L[fx[r[i]]]*r[i+1]; // z=-ln V
  const p1=1/(1+Math.exp(-z)),[A,B]=d.bits[n]?[0,p1]:[p1,1];const a=Math.max(lo,A),b=Math.min(hi,B);if(b<=a)return;
  go(n+1,0,(a-A)/(B-A),(b-A)/(B-A),waste+Math.log((hi-lo)/(b-a))/LB,fx);
 })(0,0,lo,hi,0,{});}
if(require.main===module){const out=[],memo=new Map();
for(const str of ['$,A','A,$'])for(const o of perms([1,2,3,6])){const d=dump(o+'',str),nb=d.keys.length;
 for(let k=0;k<4;k++){const vi=o.indexOf(1);const pre='D=>['+o.slice(0,k).map(x=>(x==1?'V=1':x)+',').join('')+'/*';
  for(let i=1;i<pre.length;i++){const H=pre.length-i;if(H>5)continue;
   let v=0;for(let q=i;q<pre.length;q++)v=v*142+pre.charCodeAt(q)+14;const w=142**H*i;const lo=v/w,hi=(v+1)/w;if(lo>=1)continue;
   for(const s in LV)lead(d,LV[s],lo,hi,({fx,waste,n})=>{
     const ids=Object.keys(fx).map(Number);const q=d.keys.map((k,i)=>i in fx?fx[i]:Q0[s][k]);
     const key=s+ids.map(x=>d.keys[x]+':'+fx[x]).sort().join(' ');
     if(!memo.has(key)){const w=q.map(m=>LV[s][m]);memo.set(key,b6.cost(d,d.bits,w));}
     const k0=nb*Math.log(8)/LB+waste-H-Math.log(i)/LB;out.push({est:memo.get(key)+k0,k0,key,s,str,o:o+'',k,pre,i,H,waste:waste.toFixed(2),n,q,fx:ids,d});});
 }}}
console.error('cands',out.length,'models',memo.size);out.sort((a,b)=>a.est-b.est);const cd=new Map();out.splice(400);
for(const x of out){if(!cd.has(x.key)){const q=x.q.slice();cd.set(x.key,[b6.quantCD(x.d,x.d.bits,LV[x.s],q,new Set(x.fx),false),q])}const[c,q]=cd.get(x.key);x.eff=c+x.k0;x.lv=q.join('');delete x.d;delete x.q}
out.sort((a,b)=>a.eff-b.eff);console.log('baseline eff',(out.b0||0));for(const x of out.slice(0,25)){const{est,k0,fx,...y}=x;console.log(x.eff.toFixed(3),JSON.stringify(y).slice(0,330))}
require('fs').writeFileSync('head.json',JSON.stringify(out.slice(0,200)));}
