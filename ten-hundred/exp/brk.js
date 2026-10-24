const {ev}=require('./trie.js');
const st=p=>Math.log(p/(1-p)),sq=x=>1/(1+Math.exp(-x));
const L=p=>p.slice(-1),L2=p=>p.slice(-2),D=p=>Math.min(p.length,3);
const fs_=[e=>e.k,e=>L(e.path)+e.k,e=>L2(e.path)+e.k,e=>D(e.path)+':'+e.k,e=>(e.k>0&&e.end)+':'+Math.min(e.nc,2)+':'+e.k];
const ms=fs_.map(()=>new Map());let w=fs_.map(()=>.3);const acc={};
for(const e of ev){const ss=fs_.map((f,i)=>{const c=f(e);let s=ms[i].get(c);if(!s){s={p:.5,n:0};ms[i].set(c,s)}return s});
const x=ss.map(s=>st(Math.min(Math.max(s.p,1e-4),1-1e-4)));let dot=0;for(let i=0;i<x.length;i++)dot+=w[i]*x[i];const p=Math.min(Math.max(sq(dot),1e-5),1-1e-5);
const c=-Math.log2(e.b?p:1-p);const cat=e.k==0?'END':e.k==27?'POP':'LET';acc[cat]=(acc[cat]||0)+c;acc[cat+'n']=(acc[cat+'n']||0)+1;acc[cat+(e.b)]=(acc[cat+e.b]||0)+1;
for(let i=0;i<x.length;i++)w[i]+=.003*(e.b-p)*x[i];for(const s of ss){s.n<255&&s.n++;s.p+=(e.b-s.p)/(s.n+.6)}}
for(const k in acc)console.log(k,k.length==3?(acc[k]/8).toFixed(0)+'B':acc[k]);
