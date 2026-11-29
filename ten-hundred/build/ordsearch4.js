// node sord.js tmpl seed seconds
const fs=require('fs');const {evalT}=require('./sb.js');
const T=fs.readFileSync(process.argv[2],'utf8');const m=T.match(/(["'])(_?)([a-z]{26})\1/);
let ord=[...m[3]];let seed=+process.argv[3]||1;const rnd=()=>(seed=seed*16807%2147483647)/2147483647;
const ev=o=>{try{return evalT(T.replace(m[0],()=>m[1]+m[2]+o.join('')+m[1]),{passes:1,iters:150}).all}catch(e){return 1e9}};
let best=ev(ord);console.log('start',best.toFixed(1));const t0=Date.now();
for(let it=0;Date.now()-t0<(+process.argv[4]||240)*1000;it++){
  const o=ord.slice();const i=rnd()*o.length|0,j=rnd()*o.length|0;if(i==j)continue;
  if(rnd()<.5)[o[i],o[j]]=[o[j],o[i]];else{const [c]=o.splice(i,1);o.splice(j,0,c)}
  const b=ev(o);if(b<best){best=b;ord=o;console.log(it,best.toFixed(1),JSON.stringify(ord.join('')))}
}
console.log('final',best.toFixed(1),JSON.stringify(ord.join('')));
