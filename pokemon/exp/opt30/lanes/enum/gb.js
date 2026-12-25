const{gen}=require('./en');let r=7;const R=()=>(r=r*16807%2147483647)/2147483647;const n=30;
const env=vs=>{const V={};for(const v of vs)V[v]=new Float64Array(n);for(let i=0;i<n;i++){const s=i%5==4?-1-(R()*4|0):i%5==3?NaN:1+(R()*33|0);const y=i%6==1?NaN:1+(R()*9|0);const E={t:Math.exp((R()-.4)*6),k:R()*7|0,s,y,A:y!=y?NaN:R()*9|0,l:s>0?s:NaN,j:[0,1,2,3,-y,~y,-15][R()*7|0]};for(const v of vs)V[v][i]=E[v]}return V};
const ok=v=>v.every(x=>x>0&&isFinite(x));const seen=new Set;const o=(a,b)=>{const s=`i0:${a}\ti1:${b}`;if(!seen.has(s)){seen.add(s);console.log(s)}};
console.log('tag:base');
const D=['1','2','3','4','5','6','7','8','9','.5','.8','.9','.4'];for(const a of D)for(const b of D)o(a,b);
for(const vs of ['t','k','s','y','A','j','l','ys','ty','jy'])for(const[s,p,v]of gen(env(vs),+process.argv[2]))if(/[a-zA-Z]/.test(s)&&ok(v))for(const d of ['1','2','3'])o(s,d),o(d,s);
const m=gen(env('tksyj'),3).filter(x=>/[a-z]/.test(x[0])&&ok(x[2]));for(const a of m)for(const b of m)if(a[0].length+b[0].length<6)o(a[0],b[0]);
