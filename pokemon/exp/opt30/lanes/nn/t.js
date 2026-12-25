// real JS binary form of the tiny net; core = golfed code that would be added to the decoder
const D=JSON.parse(require('fs').readFileSync(__dirname+'/D.json')),S=+process.argv[2],LR=+process.argv[3];
let core="I=k=>W[k]=W[k]||W.map(_=>Math.sin(z++)/3),T=([K,b,...a])=>(h=W.map((_,d)=>Math.tanh(a.reduce((s,k,j)=>s+I(j+'_'+k)[d],0))),o=I(K+'_'),e=S*(b-1/(1+Math.exp(-(t=h.reduce((s,x,d)=>s+x*o[d],0))))),h.map((x,d)=>{a.map((k,j)=>I(j+'_'+k)[d]+=e*o[d]*(1-x*x)),o[d]=o[d]*.9999+e*x}),t)";
var W=Array(16).fill(0),z=0,h,o,e,t,I,T,Q=[],s1=0,s2=0,S0=S;
(0,eval)("var W=Array(16).fill(0),z=0,h,o,e,t,S,I,T;"+core);
let r=1,t0=Date.now();const n0=+process.argv[4]||D.length;
for(let i=0;i<n0;i++){let [K,a,b,c,L,u,y,cn]=D[i];let q=[K,.5,a,b,c,L,u];
 (0,eval)("S=0");let t=(0,eval)("T")(q);q[1]=y;Q.push(q);(0,eval)("S="+LR);
 let f=x=>Math.log2(1+Math.exp(y?-x:x))/Math.log2(142);s1+=f(t);s2+=f(.75*cn+.25*t);
 if(K==0)for(let j=0;j<S;j++)(0,eval)("T")(Q[(r=r*16807%2147483647)%Q.length]);}
console.log('core bytes',core.length,'alone',s1.toFixed(1),'mix',s2.toFixed(1),(Date.now()-t0)/1e3+'s');
