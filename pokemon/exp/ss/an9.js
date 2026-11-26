const A=require('./an.js');const g=(k,L,j)=>[k,L>2,L>5,j];
let v=[0,1,2,3,4,5,6,7].map(m=>m/7-.4);
const ev=()=>{A.P.lev=m=>v[m];return A.fit(g,{iters:250,passes:3}).total};
let best=ev();console.log(best.toFixed(1));
for(const d of [.1,.05,.025])for(let r=0;r<2;r++)for(let i=0;i<8;i++)for(const s of [-d,d]){const o=v[i];v[i]=o+s;const t=ev();if(t<best-.05){best=t;console.log(i,v.map(x=>x.toFixed(3)).join(','),best.toFixed(1))}else v[i]=o}
console.log('final',v.map(x=>x.toFixed(3)).join(','),best.toFixed(1));
