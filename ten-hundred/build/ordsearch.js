const fs=require('fs');const {evalT}=require('./evalt.js');
let T=fs.readFileSync(process.argv[2],'utf8');const seed=+process.argv[3]||1,ITER=+process.argv[4]||300;
let rnd=seed;const R=()=>((rnd=(rnd*1103515245+12345)%2147483648)/2147483648);
let ord=T.match(/'([a-z]{26})'/)[1];
const ev=o=>evalT(T.replace(/'[a-z]{26}'/,"'"+o+"'")).ideal7;
let best=ev(ord);
for(let it=0;it<ITER;it++){
  const a=[...ord];const i=R()*26|0,j=R()*26|0;if(i==j)continue;
  if(R()<.5)[a[i],a[j]]=[a[j],a[i]];else{const [x]=a.splice(i,1);a.splice(j,0,x)}
  const o=a.join('');const v=ev(o);if(v<best){best=v;ord=o;console.log(it,best.toFixed(1),ord)}
}
console.log('final',best.toFixed(1),ord);
