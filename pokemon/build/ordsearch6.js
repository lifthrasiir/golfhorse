// node build/ordsearch6.js tmpl.js seed seconds state.json -- alphabet local search for semi-static templates.
// The weight levels are fitted once for the starting order and held fixed during the search (a trace is ~0.2 s, a fit ~20 s);
// rebuild with build6.js afterwards, and repeat the search if the refit moved the levels.
const fs=require('fs');const B5=require('./build5.js');const {fit}=require('./fit.js');
const R7="R<9e6&&(R<<=7,X=X<<7|(F+0).charCodeAt(i++))",R141="R<9e6&&(R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141)";
const T=fs.readFileSync(process.argv[2],'utf8').replace(/\n$/,'');const m=T.match(/"([^"]{30,})"\[/);const out=process.argv[5];
const lv=fit(T.replace(R141,R7),{ms:20000}).levels;
let ord=[...m[1]];let seed=+process.argv[3]||1;const rnd=()=>(seed=seed*16807%2147483647)/2147483647;
const ev=o=>{try{const P=B5.parse(T.replace(m[0],()=>'"'+o.join('')+'"['));let miss=0;const t=B5.trace(P,k=>{k=lv[k+''];if(k===undefined){miss++;return 1}return k});return t.ideal/Math.log2(P.B)+miss}catch(e){return 1e9}};
// TEMP=x (bytes) turns it into simulated annealing with a linearly decreasing temperature
const TEMP=+process.env.TEMP||0,DUR=(+process.argv[4]||240)*1000;let best=ev(ord),cur=best,bord=ord;console.log('start',best.toFixed(2));const t0=Date.now();
for(let it=0;Date.now()-t0<(+process.argv[4]||240)*1000;it++){
  const o=ord.slice();const i=rnd()*o.length|0,j=rnd()*o.length|0;if(i==j)continue;const r=rnd();
  if(r<.4)[o[i],o[j]]=[o[j],o[i]];else if(r<.8){const [c]=o.splice(i,1);o.splice(j,0,c)}else{const a=Math.min(i,j),b=Math.max(i,j);o.splice(a,b-a+1,...o.slice(a,b+1).reverse())}
  const b=ev(o);if(b<cur-TEMP*(1-(Date.now()-t0)/DUR)*Math.log(rnd())){cur=b;ord=o}
  if(b<best){best=b;bord=o;console.log(it,best.toFixed(2),JSON.stringify(o.join('')));if(out)fs.writeFileSync(out,JSON.stringify({best,ord:o.join('')}))}
}
console.log('final',best.toFixed(2),JSON.stringify(bord.join('')));
