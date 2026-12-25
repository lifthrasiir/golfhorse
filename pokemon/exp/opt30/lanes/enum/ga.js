// slot a: increments from b,t,u   usage ga.js max vars
const{gen}=require('./en');const max=+process.argv[2],vs=process.argv[3];let r=1;const R=()=>(r=r*16807%2147483647)/2147483647;const n=26,V={};for(const v of vs)V[v]=new Float64Array(n);
for(let i=0;i<n;i++){const b=i&1,T=1+Math.exp((R()-.4)*6);const s=i%5==4?-1-(R()*4|0):i%5==3?NaN:1+(R()*33|0);const q=1+2*(R()*9|0),p=2+(R()*30|0);const E={b,t:T,u:T/(T-1),k:R()*7|0,s,y:1+(R()*9|0),A:R()*9|0,p,q};for(const v of vs)V[v][i]=E[v]}
const o=new Set;for(const[s,p,v]of gen(V,max)){let pos=0,neg=0,bad=0;for(const x of v){if(x>0)pos++;else if(x<0)neg++;if(!isFinite(x))bad++}if(bad)continue;if(pos>=neg)o.add('U:'+s+'\ttag:+='+s);if(neg>pos){const m='U:-('+s+')\ttag:-='+s;o.add(m)}}
console.log('tag:base');console.log([...o].join('\n'));
