// node build/ordsearch5.js tmpl.js seed seconds [state.json] -- local search over the alphabet string of a template
// (swap / move / segment reversal; score = ideal payload bytes from build5's trace). The best order is saved after every improvement.
const fs=require('fs');const {parse,trace}=require('./build5.js');
const T=fs.readFileSync(process.argv[2],'utf8');const m=T.match(/"([^"]{30,})"\[/);const out=process.argv[5];
let ord=[...m[1]];let seed=+process.argv[3]||1;const rnd=()=>(seed=seed*16807%2147483647)/2147483647;
const ev=o=>{try{const P=parse(T.replace(m[0],()=>'"'+o.join('')+'"['));return trace(P).ideal/Math.log2(P.B)}catch(e){return 1e9}};
let best=ev(ord);console.log('start',best.toFixed(2));const t0=Date.now();
for(let it=0;Date.now()-t0<(+process.argv[4]||240)*1000;it++){
  const o=ord.slice();const i=rnd()*o.length|0,j=rnd()*o.length|0;if(i==j)continue;const r=rnd();
  if(r<.4)[o[i],o[j]]=[o[j],o[i]];else if(r<.8){const [c]=o.splice(i,1);o.splice(j,0,c)}else{const a=Math.min(i,j),b=Math.max(i,j);o.splice(a,b-a+1,...o.slice(a,b+1).reverse())}
  const b=ev(o);if(b<best){best=b;ord=o;console.log(it,best.toFixed(2),JSON.stringify(ord.join('')));if(out)fs.writeFileSync(out,JSON.stringify({best,ord:ord.join('')}))}
}
console.log('final',best.toFixed(2),JSON.stringify(ord.join('')));
