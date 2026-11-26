// node ordsearch.js tmpl gen seed seconds [startord] -- local search over the alphabet string in a template
const fs=require('fs');const {trace,ordOf}=require('./lib.js');
const T=fs.readFileSync(process.argv[2],'utf8');const gen=process.argv[3];const o0=ordOf(T);
let ord=[...(process.argv[6]||o0)];let seed=+process.argv[4]||1;const rnd=()=>(seed=seed*16807%2147483647)/2147483647;
const ev=o=>{try{return trace(T.split('"'+o0+'"').join('"'+o.join('')+'"'),gen).ideal7}catch(e){return 1e9}};
let best=ev(ord);console.log('start',best.toFixed(1));const t0=Date.now();
for(let it=0;Date.now()-t0<(+process.argv[5]||240)*1000;it++){
  const o=ord.slice();const i=rnd()*o.length|0,j=rnd()*o.length|0;
  if(rnd()<.5)[o[i],o[j]]=[o[j],o[i]];else{const [c]=o.splice(i,1);o.splice(j,0,c)}
  const b=ev(o);if(b<best){best=b;ord=o;console.log(it,best.toFixed(1),JSON.stringify(ord.join('')))}
}
console.log('final',best.toFixed(1),JSON.stringify(ord.join('')));
