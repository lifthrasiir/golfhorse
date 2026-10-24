// local search over alphabet order (letters + specials), seeded; prints improvements
const {run,SPEC}=require('./cm.js');
const vow=c=>/[aeiouy]/.test(c)?0:1;
const ctx=(s,K)=>[K,1+s.slice(-1)+K,2+s.slice(-2)+K,3+s.slice(-3)+K,4+s.slice(-4)+K,'d'+s.length+K,'c'+[...s.slice(-4)].map(vow).join('')+K];
const mix=(K,s)=>K[0]+Math.min(s.length,6);
let ord=[...(process.argv[2]||'aeoiruylntsmcdpghbkwfvzxqj'+SPEC)];
let seed=+process.argv[3]||1;const rnd=()=>(seed=seed*16807%2147483647)/2147483647;
const ev=o=>run({ctx,mix,lr:.01,ord:o.join(''),spec:''}).bytes;
let best=ev(ord);console.log('start',best.toFixed(1));
const t0=Date.now();
for(let it=0;Date.now()-t0<(+process.argv[4]||300)*1000;it++){
  const o=ord.slice();const i=rnd()*o.length|0;let j=rnd()*o.length|0;
  if(rnd()<.5){[o[i],o[j]]=[o[j],o[i]]}else{const [c]=o.splice(i,1);o.splice(j,0,c)}
  const b=ev(o);if(b<best){best=b;ord=o;console.log(it,best.toFixed(1),JSON.stringify(ord.join('')))}
}
