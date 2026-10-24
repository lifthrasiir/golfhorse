const fs=require('fs');const {trace,DEC}=require('./lib.js');
const tmpl=fs.readFileSync(process.argv[2],'utf8').replace(/\n$/,'');
const {bits}=trace(tmpl);
// capture keys per decision: K and the context strings
const traced=tmpl.replace(DEC,'(b=!!T[I++],Q.push([K,z.map(a=>a[1])]))');
const Q=[];new Function('T','Q','console',"var I=0;"+traced)(bits,Q,{log:()=>0});
for(const idx of [0,1,2,3,4,5,6,7]){
  const cnt=new Map();Q.forEach(([K,cs],j)=>{const k=cs[idx];const c=cnt.get(k)||[0,0];c[bits[j]]++;cnt.set(k,c)});
  let H=0;for(const [a,b] of cnt.values()){const n=a+b;if(a)H-=a*Math.log2(a/n);if(b)H-=b*Math.log2(b/n)}
  console.log('ctx',idx,'contexts',cnt.size,'static H chars7',(H/7).toFixed(0));
}
