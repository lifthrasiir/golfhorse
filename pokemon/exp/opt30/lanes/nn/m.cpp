#include "../sim.h"
// residual net on count-mixer internals: t=base+ v.act(U x + EmbK + bias) + g_kind.x ; causal replay
typedef float F;
int main(int c,char**v){auto D=load("_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2");int N=D.size();auto dbl=[&](string k,string d){return stod(arg(c,v,k,d));};
 const int X0=7;int cf=dbl("cf","1"),X=7+7*cf+1,H=dbl("H","16"),S=dbl("S","1000"),bs=dbl("bs","16"),ens=dbl("ens","2"),kk=dbl("kk","1");double lr=dbl("lr",".02"),Cu=dbl("Cu",".1"),Cv=dbl("Cv",".1"),Ck=dbl("Ck",".1"),Cg=dbl("Cg",".003"),iu=dbl("iu",".3"),sc=dbl("sc",".3");
 string act=arg(c,v,"act","tanh");unordered_map<string,array<double,2>>FF;vector<F>x(N*X),base(N);
 for(int i=0;i<N;i++){auto&d=D[i];int y=d.s.size();int js[7]={0,2,~y,d.u-20,1,-y,3};double t=0;vector<string>ks;
  for(int k=0;k<7;k++){int j=js[k];if(y&&j>y)continue;string s;if(j>=0&&y)for(int q=max(0,y-j);q<y;q++)s+=AL[d.s[q]];
   s+=to_string(d.K)+((y==0&&k==5)?"NaN":to_string(j));auto&a=FF.emplace(s,array<double,2>{2,1}).first->second;double l=log(a[1]/a[0]);t+=(pow(k,.2)-.8)*l;x[i*X+k]=l*sc;if(cf)x[i*X+7+k]=log((a[0]+a[1])/3)*sc;ks.push_back(s);}
  for(auto&s:ks)FF[s][d.b]+=1+d.b;x[i*X+X-1]=1;base[i]=t;}
 double B=log2(142);auto T0=chrono::steady_clock::now();vector<double>avg(N,0);
 for(int en=0;en<ens;en++){mt19937 r(en+1);normal_distribution<F>g(0,1);vector<F>U(X*H),V(H,0),E(40*H,0),G(3*X,0),a(H),h(H);for(auto&q:U)q=iu*g(r)/sqrt(X/4.);
  auto kd=[&](int i){return D[i].K<0?0:D[i].K?2:1;};auto id=[&](int i){return kk?D[i].K+5:kd(i);};
  auto fwd=[&](int i){F*p=&x[i*X],*e=&E[id(i)*H],*w=&G[kd(i)*X];F t=base[i];for(int k=0;k<X;k++)t+=w[k]*p[k];for(int d=0;d<H;d++)a[d]=e[d];for(int k=0;k<X;k++){F z=p[k],*u=&U[k*H];if(z)for(int d=0;d<H;d++)a[d]+=z*u[d];}for(int d=0;d<H;d++){h[d]=act=="tanh"?tanhf(a[d]):act=="relu"?max(a[d],0.f):a[d];t+=V[d]*h[d];}return t;};
  for(int i=0;i<N;i++){avg[i]+=fwd(i);
   if(D[i].K==0&&i)for(int q=0;q<S;q++){int m=r()%(i+1);F t=fwd(m),e=lr*(D[m].b-1/(1+expf(-t))),de=lr/(i+1);F*p=&x[m*X],*ek=&E[id(m)*H],*w=&G[kd(m)*X];
     for(int d=0;d<H;d++){a[d]=e*V[d]*(act=="tanh"?1-h[d]*h[d]:act=="relu"?a[d]>0:1);V[d]+=e*h[d];ek[d]+=a[d];}
     for(int k=0;k<X;k++){F z=p[k],*u=&U[k*H];w[k]+=e*z;if(z)for(int d=0;d<H;d++)u[d]+=z*a[d];}
     if(q%bs==bs-1){de*=bs;F f=1/(1+de/Cv);for(auto&y:V)y*=f;f=1/(1+de/Cu);for(auto&y:U)y*=f;f=1/(1+de/Ck);for(auto&y:E)y*=f;f=1/(1+de/Cg);for(auto&y:G)y*=f;}}}
 }
 double t=0,e=0,mm=0;for(int i=0;i<N;i++){double q=avg[i]/ens,cc=log2(1+exp(D[i].b?-q:q));t+=cc;if(!D[i].K)e+=cc;if(D[i].K<0)mm+=cc;}
 printf("avg %.2f mix 0 E=%.1f M=%.1f %.1fs\n",t/B,e/B,mm/B,chrono::duration<double>(chrono::steady_clock::now()-T0).count());
 string dn=arg(c,v,"o","");if(dn.size()){for(auto&q:avg)q/=ens;ofstream f(dn,ios::binary);f.write((char*)avg.data(),8*N);}}
