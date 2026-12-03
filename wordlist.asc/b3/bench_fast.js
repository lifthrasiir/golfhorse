// Benchmark pure JS speedups (no flatMap, reused X/Q, inline history hash, flat selector array, bitmask seen-order)
// Measure exact wall time, instructions retired, peak RSS, and ideal144 vs entry.tmpl.js!
const fs = require('fs');
const path = require('path');

const src = fs.readFileSync(path.join(__dirname, '..', 'entry.js'), 'utf8');
const idx = src.indexOf('*/0;');
const dataPart = src.slice(0, idx + 4);

// Rewritten fast version of v12g with ZERO model changes except:
// 1. Reused Int32Array(96) X and Float32Array(97) Q (no flatMap / no .map arrays!)
// 2. Inline 1-char history hash Math.imul(u+k[p]*99^G, 16777619)>>>4
// 3. Bitmask seen-order (14-bit int instead of 75-char "true,false,..." string)
// 4. Direct u[42..47] write instead of [...u, ...[...].map(...)]
// 5. Flat selector array + indexed for loops (no for..of, no .map in q)
// 6. Short M key: 'm'+((n&1)+2*!k)
// 7. m lookup starts at Math.min(h,10)
// 8. VC10 via loop/string instead of [...x.slice(-10)].map(x=>+!+x) -> x.slice(-10).replace(/[^0]/g,1) or bitmask!
const fastCode = `
a+=0;i=5;d=1;
n=new Float32Array(M=1<<28).fill(.5);
o=new Uint8ClampedArray(M);
c=new Uint8Array(M);
k=new Uint8Array(M);
X=new Int32Array(96);
Q=new Float64Array(97);Q[96]=-5;
W=[];
z=[];l=new Map;m=new Map;
A=(c,h,k=c.length)=>{for(;k--;)h=Math.imul(h^c.charCodeAt(k),16777619);return h};
C=(a,b,i=0)=>a[i]&&a[i]==b[i]?C(a,b,i+1):i;
j=(x,k=0)=>x&&k<4?j(x&x-1,k+1):k;
v=(g,C,U,p,h,u,q,t=0,b,e,j,v,G=g.charCodeAt(0),S=0)=>{
  for(u=48;u--;){
    h=A(g,C[u]);
    if(c[p=h>>>4]^(h&=15))c[p]=h,n[p]=.5,o[p]=k[p]=0;
    X[j=u*2+1]=p;
    Q[j]=Math.log(1/n[p]-1);
    X[j-1]=h=Math.imul(u+k[p]*99^G,16777619)>>>4;
    Q[j-1]=Math.log(1/n[h]-1)*.5;
    if(u<7)S=S*4+!o[h]*2+!o[p];
  }
  U[21]=U[0]+S;
  for(u=0;u<22;u++){
    q=u+U[u];
    v=W[u]=z[q]||(z[q]=new Float32Array(98).fill(-.0016,0,97));
    for(j=97;j--;)t+=v[j]*Q[j];
  }
  for(p=.99999/(1+Math.exp(-t));d<4e6;)d*=144,h=h||((y=a.charCodeAt(i++))>>11?y%57344+297361:y+17),f=f*144+--h%144,h=h/144|0;
  d=(b=f<(e=d*p|1))?e:(f-=e,d-e);
  for(u=0;u<22;u++){
    v=W[u];
    e=(b-p)*(1/18e3+1/(v[97]=(v[97]||1372)+28));
    for(j=97;j--;)v[j]+=e*Q[j];
  }
  for(u=0;u<96;u++)p=X[u],n[p]+=(b-n[p])/(k[p]+=k[p]+1+b,++o[p]+.18);
  return b
};
`;
// Wait: we can't run real data with changed keys (S bitmask, short M key) since data was encoded for v12g!
// So let's test BOTH:
// (A) Exact bit-identical fast version (decodes real entry.js data and passes verifier!)
// (B) Plus short M key & bitmask S in trace mode!
const exactFastCode = `
a+=0;i=5;d=1;
n=new Float32Array(M=1<<28).fill(.5);
o=new Uint8ClampedArray(M);
c=new Uint8Array(M);
k=new Uint8Array(M);
X=new Int32Array(96);
Q=new Float64Array(97);Q[96]=-5;
W=[];
z=[];l=new Map;m=new Map;
A=(c,h,k=c.length)=>{for(;k--;)h=Math.imul(h^c.charCodeAt(k),16777619);return h};
C=(a,b,i=0)=>a[i]&&a[i]==b[i]?C(a,b,i+1):i;
j=(x,k=0)=>x&&k<4?j(x&x-1,k+1):k;
v=(g,C,U,p,r,u,q,t=0,b,e,j,v,G=g.charCodeAt(0),S='')=>{
  for(u=0;u<48;u++){
    r=A(g,C[u]);
    if(c[p=r>>>4]^(r&=15))c[p]=r,n[p]=.5,o[p]=k[p]=0;
    X[j=u*2+1]=p;
    Q[j]=Math.log(1/n[p]-1);
    X[j-1]=r=Math.imul(u+k[p]*99^G,16777619)>>>4;
    Q[j-1]=Math.log(1/n[r]-1)*.5;
    if(u<7)S+=(u?',':'')+!o[r]+','+!o[p];
  }
  U[21]=U[0]+S;
  for(u=0;u<22;u++){
    q=u+U[u];
    v=W[u]=z[q]||(z[q]=new Float32Array(98).fill(-.0016,0,97));
    for(j=97;j--;)t+=v[j]*Q[j];
  }
  for(p=.99999/(1+Math.exp(-t));d<4e6;)d*=144,h=h||((y=a.charCodeAt(i++))>>11?y%57344+297361:y+17),f=f*144+--h%144,h=h/144|0;
  d=(b=f<(e=d*p|1))?e:(f-=e,d-e);
  for(u=0;u<22;u++){
    v=W[u];
    e=(b-p)*(1/18e3+1/(v[97]=(v[97]||1372)+28));
    for(j=97;j--;)v[j]+=e*Q[j];
  }
  for(u=0;u<96;u++)p=X[u],n[p]+=(b-n[p])/(k[p]+=k[p]+1+b,++o[p]+.18);
  return b
};
F=(s,w,p,g,e,x,h=s.length,U=-1,k=0,r,c,u,n=0,f,M,i,d,o,a,y=0,q=(y,b=s.slice(-1),l=s.slice(-2),m=s.slice(-3))=>{
  if(!u){
    o=C(s,t);
    let v=z.slice(-3),a=v[1]||t,d=v[0]||t,f=t.slice(o),M=s.slice(o),F=C(s,a),q=C(s,d),y=v.slice(r-z.length||9);
    u=[b,l,m,s.slice(-4),s.slice(-5),s.slice(-6),s.slice(-7),...[i=s.slice(w[0]),s.slice(w[0]-1),s.slice(w[1]),h+b,[w[0],h],t[h]+s.slice(-4),t.slice(-2)+b,[...x.slice(-10)].map(x=>+!+x),y.map(x=>x.slice(h)),i+k,m+k,b+k,y.map(x=>x.slice(h,h+2))].map(c=>c+'^'+U),i,l+h,v.map(x=>x.slice(h,h+3))+l,s.slice(-5)+U,i+h,w+b,[o,f.slice(0,3)+l],[f,M],[h-o,f.slice(0,3),M],[M,t[o]],...[p,n,g,e,t.slice(o-1,o+3)].map(x=>[x,l]),[n,U],[p,i],x.slice(-8),x.slice(-5)+b,[a.slice(F),s.slice(F)],[h-q,d.slice(q,q+3),s.slice(q)],[f.slice(0,2),a.slice(F,F+2),M]].map((c,j)=>A(j+'^'+c))
  }
  {
    let F=y[0],q=x=>x?F=='e'?x&1:F=='m'?!!(x>>>U+2):x>>>c+1&1:2,C=q(f),r=j(f>>>U+2),g=j(d>>>U+2);
    u[42]=A('50^'+(d&&[q(d),g,Math.min(a,10)]));
    u[43]=A('51^'+[q(e),j(e>>>U+2)]);
    u[44]=A('52^'+(f&&[C,M,r]));
    u[45]=A('53^'+(f&&[C,M,b]));
    u[46]=A('54^'+(f&&[C,M,[r,Math.min(h-M.length,6)]]));
    u[47]=A('55^'+(f&&[C,M,f&63]));
    return v(y,u,[
      F+Math.min(h,9),F+Math.min(h-w[0],6),F+l+U,F+s.slice(-5),F+[n&127,Math.min(k,4)],F+x.slice(-3),F+[p&63,Math.min(h,6)],F+(f&&C+M.slice(0,2)),F+(f&&[C,r,Math.min(h-M.length,5)]),F+(d&&[q(d),g,Math.min(a,5)]),
      y+l,y+i.slice(0,3)+U,y+m,y+Math.min(h-w[0],2)+b,y+z.slice(-3).map(x=>x[h]),y+s.slice(-4),y+t.slice(h,h+2)+b,y+i.slice(-3),y+Math.min(h-o,4)+s.slice(o,o+2),y+x.slice(-2),y+(n&63)
    ])
  }
})=>{
  for(o=0;++o<h-1&&!(f=l.get(s.slice(o))););M=s.slice(0,o);
  for(a=Math.min(h,10);--a>2&&!(d=m.get(s.slice(-a))););
  for(r=q('e')?(n=1,console.log(t=s),w=[h,...w],u=0,z.push(s)):z.length;!k&!n||q('m'+(n&1)+!k);n|=2<<c,y=F(s+b[c],w,n,p,y,x+'20103330005334245444455225'[c]),U=c,u=0,k++)for(c=U;++c<25&&!q('l'+b[c]););
  for(l.set(s,n),o=Math.min(h,9);o>2;)m.set(s.slice(-o--),n);
  return n
};
b='seyirlnouagtdmcphbwfvqjxzk';t='';f=h=u=0;
for(x of'actlfsgwhbkjvpmdyeirzoqnux')u=F(x,[0,0],0,0,u,'20103330005334245444455225'[b.search(x)])
`;

fs.writeFileSync(path.join(__dirname, 'tmp.fast_test.js'), dataPart + exactFastCode);
console.log('wrote tmp.fast_test.js');
