g=_=>/*DATA*/0;S=g+0;i=5;R=1;X=0;
P=new Float64Array(M=1<<26).fill(.5);N=new Uint8Array(M);Z={};O=[];V='';
G=(K,C,U)=>{
  x=C.map((c,j)=>{for(c=j+K+c,h=k=0;k<c.length;)h=Math.imul(h^c.charCodeAt(k++),16777619);return h>>>6});
  q=x.map(j=>Math.log((p=Math.min(Math.max(P[j],1e-4),1-1e-4))/(1-p)));q.push(.3);
  w=U.map((u,j)=>Z[j+u]=Z[j+u]||q.map(_=>.03));
  t=0;w.map(v=>v.map((v,j)=>t+=v*q[j]));
  m=1/(1+Math.exp(-t));
  z=(t<-8?-8:t>8?8:t)*2+16;f=z-(o=z|0);if(o>31)o=31,f=1;
  a=[K,K+C[1]].map(u=>Z['a'+u]=Z['a'+u]||[...Array(33)].map((_,j)=>1/(1+Math.exp(8-j/2))));
  p=0;a.map(v=>p+=v[o]*(1-f)+v[o+1]*f);p=p/4+m/2;
  p=p<1/8192?1/8192:p>1-1/8192?1-1/8192:p;
  for(;R<9e6;R*=128)X=X*128+(S.charCodeAt(i++)&127);
  R=(b=X<(y=R*p|0))?y:(X-=y,R-y);
  w.map(v=>v.map((_,j)=>v[j]+=.001*(b-m)*q[j]));
  a.map(v=>{v[o]+=(b-v[o])*.02*(1-f);v[o+1]+=(b-v[o+1])*.02*f});
  x.map(j=>{P[j]+=(b-P[j])/(N[j]+1.5);N[j]<250&&N[j]++});
  return b
};
F=(s,w,L=s.length,l=-1,k=0,e,r,c,B=K=>G(K,[...[0,1,2,3,4,5,6,7,9].map(j=>s.slice(L-j)),...[s.slice(-2),y=w[0]+1?s.slice(w[0]):'#'+s,s.slice(w[0]-1),w[1]+1?s.slice(w[1]):'#'+s,s.slice(w[0]-2),L+s.slice(-1),V.slice(L,L+3)+s.slice(-2),(w[0]|0)+','+L,V.slice(L),V.slice(L,L+1)+s.slice(-4),V.slice(-3)+s.slice(-1),s.slice(-6).replace(/[aeiou]/g,0).replace(/[^0]/g,1),O.slice(r).slice(-3).map(x=>x.slice(L))].map(c=>c+'^'+l),y,s.slice(-2)+L],[K,K[0]+Math.min(L,12),K[0]+Math.min(y.length,6),K[0]+s.slice(-1),K+s.slice(-2),K+y.slice(0,2)+l,K+s.slice(-3),K+s.slice(-2)+l,K+V.slice(L,L+1),K+Math.min(L-(w[0]|0),5)+s.slice(-1)]))=>{
  if(e=s&&B('E'))console.log(V=s),O.push(s),w=[L,...w];
  for(r=O.length;!k&&!e&&s||B('M'+(e|0)+(k>0));k++){
    for(c=l+1;c<25&&!B('L'+Y[c]);c++);
    F(s+Y[c],w);l=c
  }
};
Y='seiarntolcdugpmhbyfvkwzxjq';F('',[])
