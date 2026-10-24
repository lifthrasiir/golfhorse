// Fast approximate clone of decoder v4's model (hashed contexts, typed arrays). cost(text) -> payload chars.
const HB=22,HM=(1<<HB)-1;
const G=new Float64Array(1<<HB),GU=new Int32Array(1<<HB);let epoch=0;
const _A=s=>s.replace(/\w/g,c=>1/c?0:'a');
const DEF={skip:[1,4,6],extra:[p=>_A(p.slice(-4)),p=>{const l=p.slice(p.lastIndexOf('\n')+1);return _A(p.slice(-1))+(l.split('(').length-l.split(')').length)}]};
function cost(T,o0={}){const o={...DEF,...o0};const LR=o.lr??99,W0=o.w0??.15,DC=o.dc??.9,INC=o.inc??6,LC=o.lc??2;
  epoch++;const n=T.length,code=new Uint8Array(n);for(let i=0;i<n;i++)code[i]=T.charCodeAt(i);
  const EX=o.extra||[],NB=o.shape===false?7:8,NI=NB+EX.length,NW=16;const W1=new Float64Array(128*NW).fill(W0),W2=new Float64Array(128*NW).fill(W0),W3=new Float64Array(4096*NW).fill(o.w3??0);let p3=0;
  let bits=0,ls=0;const h=new Int32Array(16),q=new Float64Array(16),ix=new Int32Array(32);const hs=(str,salt)=>{let x=salt*0x9E3779B1|0;for(let k=0;k<str.length;k++)x=Math.imul(x^str.charCodeAt(k),0x01000193);return x};const isd=x=>x>=48&&x<=57;
  for(let i=0;i<n;i++){
    // context hashes for orders 0..5 and line ctx
    for(let j=0;j<6;j++){let x=(j+1)*0x9E3779B1|0;for(let k=Math.max(0,i-j);k<i;k++)x=Math.imul(x^code[k],0x01000193);h[j]=x}
    {let x=0x7feb352d;for(let k=ls;k<Math.min(ls+LC,i);k++)x=Math.imul(x^code[k],0x01000193);x=Math.imul(x^(i?code[i-1]:255),0x01000193);x=Math.imul(x^2,0x85ebca6b);h[6]=x}
    {let k=i,lo=Math.max(0,i-99),d1=0,d2=0,sep=0;while(k>lo&&isd(code[k-1])){k--;d1++}if(k>lo){sep=code[k-1];if(sep==95||sep>=65&&sep<=90||sep>=97&&sep<=122)sep=97;k--;while(k>lo&&isd(code[k-1])){k--;d2++}}
     h[7]=Math.imul((d1*131+d2)*257+sep+1,0x9E3779B1)^0x5bd1e995}
    if(EX.length){const pre=T.slice(Math.max(0,i-200),i);EX.forEach((f,e)=>h[NB+e]=hs(f(pre,T,i),77+e))}
    let pc=i?code[i-1]:0;const ch=code[i];if(o.sel3)p3=(hs(o.sel3(T.slice(Math.max(0,i-200),i)),9)>>>0)%4096;if(o.sel2){pc=(hs(o.sel2(T.slice(Math.max(0,i-200),i)),5)>>>0)%127+1}
    for(let c=1,k=6;k>=0;k--){
      const b=ch>>k&1;let t=0;
      for(let j=0;j<NI;j++){if(o.skip&&o.skip.includes(j)){ix[j]=-1;q[j]=0;continue}const base=(Math.imul(h[j]^c,0x2c1b3c6d)>>>0)&HM&~1;ix[j]=base;
        if(GU[base]!==epoch){GU[base]=epoch;G[base]=0;G[base+1]=0}
        const r=(Math.trunc(G[base])+1)/(Math.trunc(G[base+1])+1);q[j]=Math.log(r);t+=q[j]*(W1[c*NW+j]+W2[pc*NW+j]+(o.sel3?W3[p3*NW+j]:0))}
      const p=1/(1+Math.exp(t));const cb=-Math.log2(b?p:1-p);bits+=cb;if(o.per)o.per[i]=(o.per[i]||0)+cb;
      for(let j=0;j<NI;j++){const e=(b-p)*q[j]/LR;W1[c*NW+j]-=e;W2[pc*NW+j]-=e;if(o.sel3)W3[p3*NW+j]-=e;const base=ix[j];if(base<0)continue;G[base+b]=INC+Math.trunc(G[base+b]*DC);G[base+1-b]*=DC}
      c=c*2+b;
    }
    if(ch===10)ls=i+1;
  }
  return bits/7;
}
module.exports={cost,DEF};
if(require.main===module){const t=Date.now();console.log(cost(require('fs').readFileSync(process.argv[2],'utf8')).toFixed(1),Date.now()-t,'ms')}
