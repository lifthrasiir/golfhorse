const fs=require('fs');const {trace}=require('../../build/lib.js');
const st=JSON.parse(fs.readFileSync(process.argv[2]));const r=trace(fs.readFileSync(process.argv[3],'utf8'));
const W=fs.readFileSync('../../wordle.txt','utf8').trim().split('\n');const pre=[1,2,3,4,5].map(n=>new Set(W.map(w=>w.slice(0,n))));const Y=st.Y;
const D=[];(function rec(s){let k=0,q;for(const c of Y){const b=pre[s.length].has(s+c)?1:0;D.push({s,c,k,q,b});if(b){if(s.length<4)rec(s+c);k++;q=c;}}})('');
const n=st.feats.length,V=x=>Y.search(x)<6;const cnt=st.feats.map(()=>new Map());const I=st.Z.map(z=>2**(2-z%11)),A1=st.Z.map(z=>3**(5-z/11));const wts=new Map();
for(let i=0;i<D.length;i++){const d=D[i],sk=d.s.length*2+!d.k;let w=wts.get(sk);if(!w)wts.set(sk,w=new Float64Array(n).fill(.04));let t=1;const ks=[],lg=[];
 for(let j=0;j<n;j++){const sp=st.feats[j],el=[d.c,d.q,d.k,...d.s];let key='';for(let m=0;m<el.length;m++){const g=sp[m];key+=(g==0?el[m]:g==1?V(el[m]):'')+',';}
  const c=cnt[j].get(key)||[0,0];ks.push(key);const y=(c[0]*I[j]+.2)/(c[1]+A1[j]);lg.push(Math.log(y));t*=y**w[j];}
 const tq=r.Q[i];if(Math.abs(tq-(1+t))>1e-9*tq){console.log('diverge at',i,d,tq,1+t);break;}
 const p=1/(1+t);for(let j=0;j<n;j++){w[j]-=(d.b-p)*lg[j]/st.lr;const c=cnt[j].get(ks[j])||[0,0];c[d.b]++;cnt[j].set(ks[j],c);}}
