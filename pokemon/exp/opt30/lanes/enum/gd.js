const{gen}=require('./en');let r=7;const R=()=>(r=r*16807%2147483647)/2147483647;const n=40;
const mx=+process.argv[2],vs=process.argv[3];const V={};for(const v of vs)V[v]=new Float64Array(n);for(let i=0;i<n;i++){const s=i%4==3?-1-(R()*4|0):i%4==2?NaN:1+(R()*33|0);const y=i%10==9?NaN:1+(R()*9|0);const E={s,y,A:y!=y?NaN:R()*9|0,l:s>0?s:NaN};if(E.l!=E.l&&s!=s&&i%8==2)0;for(const v of vs)V[v][i]=E[v]}
const base=process.argv[4].split(',');console.log('cx:'+base);const out=[];
for(const[s,p,v]of gen(V,mx,{keepPrec:0})){if(!/[a-zA-Z]/.test(s)&&s.length>2)continue;if(/^[1-9]$/.test(s)&&base.includes(s))continue;
 for(let i=0;i<base.length;i++){const b=base.slice();b[i]=s;out.push(b)}if(process.argv[5])for(const i of process.argv[5].split(',')){const b=base.slice();b.splice(+i,0,s);out.push(b)}}
// key: x
for(const b of out)console.log('cx:'+b)
