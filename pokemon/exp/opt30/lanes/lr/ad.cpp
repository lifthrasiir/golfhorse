#include "../sim.h"
// update-rule variants for the online diagonal model; features as in gr.cpp log
int main(int c,char**v){auto D=load(arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2"));int N=D.size();double TL=stod(arg(c,v,"tl","15"));
 int J=7;vector<array<int,12>>I(N);map<vector<int>,int>M;auto cl=[&](int x){return x<0?0:x==0?1:x<7?2:x<28?3:4;};
 for(int i=0;i<N;i++){auto&d=D[i];int S=d.s.size(),K=d.K,n=i?D[i-1].b:0,k2=K<0?0:cl(K);auto g=[&](int q){return q<=S?d.s[S-q]:-1;};int a=g(1),b=g(2),e=g(3);
  vector<int>f[12]={{K,a},{k2,d.L,K==b},{k2,d.u,d.l},{K,a,b,d.prev<0},{k2,cl(a),cl(b),cl(e),K==a},{K,a,e},{K,d.L,n}};
  for(int j=0;j<J;j++){f[j].push_back(100+j);I[i][j]=M.emplace(f[j],M.size()).first->second;}}
 int W=M.size();const double B=log(142);
 auto run=[&](int md,const vector<double>&x){vector<double>w(W,0),q(W,0);double tot=0;for(int i=0;i<N;i++){double t=x[J],S=0;for(int j=0;j<J;j++){int z=I[i][j];if(!q[z])q[z]=x[J+3]?x[j]*0+x[J+3]:1/x[j];t+=w[z];S+=1/q[z];}
   double k=(md==0)?1/sqrt(1+x[J+1]*.3927*S):1;double p=1/(1+exp(-k*t));int b=D[i].b;tot-=log(b?p:1-p);double g=k*(b-p),h=k*k*p*(1-p);double sc=md==0?1:x[J+2];
   for(int j=0;j<J;j++){int z=I[i][j];double q0=q[z];
     if(md==0||md==1){q[z]=1/(1/q0-h/q0/q0);w[z]+=sc*g/q0;}       // ADF (k or none)
     if(md==2){q[z]+=h;w[z]+=sc*g/q[z];}                       // post precision
     if(md==3){q[z]+=h;w[z]+=sc*g/q0;}
     if(md==4){q[z]+=g*g;w[z]+=sc*g/q[z];}                     // empirical fisher post
     if(md==5){q[z]+=g*g;w[z]+=sc*g/q0;}
     if(md==6){q[z]+=p;w[z]+=sc*g/q[z];}
     if(md==7){q[z]+=fabs(g);w[z]+=sc*g/q[z];}
     if(md==8){q[z]+=.1;w[z]+=sc*g/q[z];}
     if(md==9){q[z]+=g*g;w[z]+=sc*g/sqrt(q[z]);}
   }}return tot/B;};
 for(int eq:{0,1})for(int md=0;md<10;md++){vector<double>x={.646,2.5,.466,.402,.78,.97,.11,-2.2,.4,1,eq?1.5:0.};double best=run(md,x);auto T0=chrono::steady_clock::now();vector<double>st(x.size(),1.8);
  for(;;){bool al=false;for(size_t j=0;j<x.size();j++){if(x[j]==0||st[j]<1.05||(eq&&j<(size_t)J)||(j==(size_t)J+1&&md)||(j==(size_t)J+2&&!md))continue;al=true;double o=x[j];bool ok=false;for(double m:{st[j],1/st[j]}){x[j]=o*m;double y=run(md,x);if(y<best-.005){best=y;ok=true;break;}x[j]=o;}if(!ok)st[j]=sqrt(st[j]);}
   if(!al||chrono::duration<double>(chrono::steady_clock::now()-T0).count()>TL)break;}
  printf("eq=%d md=%d %.2f",eq,md,best);for(double z:x)printf(" %.3g",z);puts("");fflush(stdout);}
}
