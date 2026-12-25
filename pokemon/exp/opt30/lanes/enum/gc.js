const{gen}=require('./en');let r=7;const R=()=>(r=r*16807%2147483647)/2147483647;const n=30;
const mx=+process.argv[2],vs=process.argv[3];const V={};for(const v of vs)V[v]=new Float64Array(n);for(let i=0;i<n;i++){const s=i%5==4?-1-(R()*4|0):i%5==3?NaN:1+(R()*33|0);const y=1+(R()*9|0),q=1+2*(R()*9|0),p=2+(R()*30|0);const E={t:Math.exp((R()-.4)*6),k:R()*7|0,s,y,A:R()*9|0,l:s>0?s:NaN,j:[0,1,2,3,-y,~y,-15][R()*7|0],p,q,r:p/q};for(const v of vs)V[v][i]=E[v]}
console.log('tag:base');for(const[s,p,v]of gen(V,mx,{keepPrec:9}))if(/k/.test(s)&&v.filter(isFinite).length>20)console.log('W:^'+s);
