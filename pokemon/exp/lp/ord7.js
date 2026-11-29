// node exp/lp/ord7.js tmpl seed seconds -- alphabet search with oracle bits (xp.js), first char (pad) fixed; levels fitted once.
const fs=require('fs');const B5=require('../../build/build5.js');const X=require('../or/xp.js');
const T=fs.readFileSync(process.argv[2],'utf8').replace(/\n$/,'');const m=T.match(/"([^"]{30,})"\[/);
const D=X.dump(T);const lv=X.fit(D,{ms:15000}).levels;
let ord=[...m[1]];let seed=+process.argv[3]||1;const rnd=()=>(seed=seed*16807%2147483647)/2147483647;
const ev=o=>{try{const src=T.replace(m[0],()=>'"'+o.join('')+'"[');const P=B5.parse(src);P.bits=X.getBits(src);let miss=0;const t=B5.trace(P,k=>{k=lv[k+''];if(k===undefined){miss++;return 1}return k});return t.ideal/Math.log2(P.B)+miss}catch(e){return 1e9}};
let best=ev(ord);console.log('start',best.toFixed(2));const t0=Date.now();
for(let it=0;Date.now()-t0<(+process.argv[4]||240)*1000;it++){
  const o=ord.slice();const i=1+rnd()*(o.length-1)|0,j=1+rnd()*(o.length-1)|0;if(i==j)continue;const r=rnd();
  if(r<.4)[o[i],o[j]]=[o[j],o[i]];else if(r<.8){const [c]=o.splice(i,1);o.splice(j,0,c)}else{const a=Math.min(i,j),b=Math.max(i,j);o.splice(a,b-a+1,...o.slice(a,b+1).reverse())}
  const b=ev(o);if(b<best){best=b;ord=o;console.log(it,best.toFixed(2),JSON.stringify(o.join('')))}
}
console.log('final',best.toFixed(2),JSON.stringify(ord.join('')));
