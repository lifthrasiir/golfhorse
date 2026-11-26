const A=require('./an.js');const g=(...a)=>a;
let v=[0,1,2,3].map(m=>m/3-.4);
const ev=()=>{A.P.lev=m=>v[m];return A.fit(g,{iters:300,passes:4}).total};
let best=ev();console.log(best.toFixed(1));
for(const d of [.1,.05,.025])for(let r=0;r<2;r++)for(let i=0;i<4;i++)for(const s of [-d,d]){const o=v[i];v[i]=o+s;const t=ev();if(t<best-.05){best=t;console.log(i,v.map(x=>x.toFixed(3)).join(','),best.toFixed(1))}else v[i]=o}
console.log('final',v.map(x=>x.toFixed(3)).join(','),best.toFixed(1));
