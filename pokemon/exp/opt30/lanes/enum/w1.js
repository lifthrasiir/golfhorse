const{gen}=require('./en');let r=7;const R=()=>(r=r*16807%2147483647)/2147483647;const n=48;const out=new Set;
for(const vs of ['s','y','A','p','q','t','j','b','sk','yk','tk','jk']){const V={};for(const v of vs)V[v]=new Float64Array(n);for(let i=0;i<n;i++){const y=i%8==1?NaN:1+(R()*9|0),s=i%5==4?-1-(R()*4|0):i%5==3?NaN:1+(R()*33|0);const E={y,s,A:y!=y?NaN:R()*9|0,p:2+(R()*30|0),q:1+2*(R()*9|0),t:Math.exp((R()-.4)*6),k:R()*7|0,b:R()*2|0,j:[0,1,2,3,-y,~y,-15][R()*7|0]};for(const v of vs)V[v][i]=E[v]}
 for(const[s,p,v]of gen(V,vs.length>1?3:4,{keepPrec:8})){if(!/[a-z]/i.test(s)||!v.some(x=>x))continue;const P=q=>p>=q?s:`(${s})`;const e=s;
  if(p>7&&v.every(x=>x!=x||Math.abs(x)<1.5)){if(e[0]!='-')out.add(`k**.2-.8+${e}`);if(e[0]!='-')out.add(`k**.2-.8-${e}`)}
  if(p>7&&v.every(x=>x>.3&&x<2.5))for(const b of ['.7','.8','.9','.4'])if(e[0]!='-')out.add(`k**.2-${b}*${P(9)}`),out.add(`k**.2-${P(8)}`);
  if(p>8&&v.every(x=>x>0&&x<1.5))for(const b of ['.7','.8','.9'])out.add(`k**${P(9)}-${b}`);
  if(v.every(x=>x>0&&x<3))for(const b of ['.1','.2','.3'])if(p>8)out.add(`k**(${b}*${e})-.8`)}}
console.log('i1:5**!y\tmk:~l|7\tW:^k**.2-.8');for(const e of out)console.log('i1:5**!y\tmk:~l|7\tW:^'+e);
