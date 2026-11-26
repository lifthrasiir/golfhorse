// node os2.js tmpl gen seed seconds -- local search over both orders of a (v?"Y1":"Y0") template
const fs=require('fs');const {trace}=require('./lib.js');
let T=fs.readFileSync(process.argv[2],'utf8');const gen=process.argv[3];
const RX=/\(v\?"([^"]*)":"([^"]*)"\)/;let [,a,b]=T.match(RX);let ords=[[...a],[...b]];
let seed=+process.argv[4]||1;const rnd=()=>(seed=seed*16807%2147483647)/2147483647;
const mk=o=>T.replace(RX,()=>'(v?"'+o[0].join('')+'":"'+o[1].join('')+'")');
const ev=o=>{try{return trace(mk(o),gen).ideal7}catch(e){return 1e9}};
let best=ev(ords);console.log('start',best.toFixed(1));const t0=Date.now();
for(let it=0;Date.now()-t0<(+process.argv[5]||240)*1000;it++){
  const o=ords.map(x=>x.slice());const w=rnd()<.5?0:1,x=o[w];const i=rnd()*x.length|0,j=rnd()*x.length|0;
  if(rnd()<.5)[x[i],x[j]]=[x[j],x[i]];else{const [c]=x.splice(i,1);x.splice(j,0,c)}
  const v=ev(o);if(v<best){best=v;ords=o;console.log(it,best.toFixed(1),JSON.stringify(o.map(y=>y.join(''))))}
}
console.log('final',best.toFixed(1),JSON.stringify(ords.map(y=>y.join(''))));fs.writeFileSync(process.argv[2]+'.best',mk(ords));
