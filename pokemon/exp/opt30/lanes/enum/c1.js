const{gen}=require('./en');let r=7;const R=()=>(r=r*16807%2147483647)/2147483647;const n=45;const out=new Set;
for(const vs of ['A','l','y','Al','yl','yA','yAl']){const V={};for(const v of vs)V[v]=new Float64Array(n);for(let i=0;i<n;i++){const y=i%9==1?NaN:1+(R()*9|0);const E={y,A:y!=y?NaN:R()*9|0,l:i%7==2?NaN:1+(R()*33|0)};for(const v of vs)V[v][i]=E[v]}
 for(const[s,p,v]of gen(V,vs.length>1?+process.argv[4]:3,{ops:['+','-','*','/','%','|','^','<','>','>>']}))if(/[a-z]/i.test(s)&&new Set(v).size>1)out.add(s)}
for(const D of [2,3,4,5,6,7,8,9,14,19,24,29])for(const a of ['~l','-l','l'])for(const b of ['A','y','~A','A*2','A/9','y/2'])if(a!='l')out.add(`${a}/${D}-${b}`);else out.add(`${a}/${D}-${b}-9`);
for(const D of [2,3,7,8,9])for(const c of ['y','9','5','y*2'])out.add(`A/${D}-${c}`),out.add(`~A/${D}-${c}`),out.add(`A/${D}+~y`),out.add(`~A/${D}`),out.add(`-A/${D}`);
for(const q of ['.1','.5','1.1','1.5','2.1','2.5','3.1','3.5','4','5','.2','1.2','2.2','0','-1','-9','!0'])out.add(q);
const b=process.argv[2].split(',');const ti=+process.argv[3];console.log('cx:'+b);for(const e of out){for(let i=0;i<b.length;i++)if(i!=ti){const c=b.slice();c[i]=e;console.log('cx:'+c)}console.log('cx:'+[...b,e])}
for(let i=0;i<b.length;i++)if(i!=ti)console.log('cx:'+b.filter((_,j)=>j!=i));
