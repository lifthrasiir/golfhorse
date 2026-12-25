// Online Bayesian GP classification (ADF, logistic with probit-style scaling), one GP per K.
// v_i=k(x,x_i)-sum_{j<i} u_j U_ij ; u_i=v_i*sqrt(gamma_i) ; m=sum u_i a_i ; S=k(x,x)-sum u_i^2
#include "../sim.h"
#include <thread>
#include <atomic>
struct P{int s[8];int L,u,l,prev,n,K;};
typedef vector<double> VD;
extern double kern(const P&a,const P&b,const double*c);
extern vector<string> pn; extern VD p0; 
static vector<vector<int>> G; static vector<P> X; static double M0=0;static vector<Dec> D; static VD lo,lv;
static double PI8=M_PI/8;
static double runK(const vector<int>&I,const VD&c){int n=I.size();static thread_local vector<float> U;if(U.size()<(size_t)n*(n+1)/2)U.resize((size_t)n*(n+1)/2);vector<float>v(n+8),a(n),sg(n);double tot=0;
  for(int t=0;t<n;t++){const P&x=X[I[t]];float*row=&U[(size_t)t*(t+1)/2];double m=M0,S=kern(x,x,c.data());
    for(int i=0;i<t;i++){const float*r=&U[(size_t)i*(i+1)/2];float q=0;for(int j=0;j<i;j++)q+=row[j]*r[j];float w=(kern(x,X[I[i]],c.data())-q)*sg[i];row[i]=w;m+=w*a[i];S-=(double)w*w;}
    if(S<0)S=0;double k=1/sqrt(1+PI8*S);double z=k*m;double p=1/(1+exp(-z));int b=D[I[t]].b;tot+=log2(1+exp(b?-z:z));lo[I[t]]=z;
    double g=k*(b-p),ga=k*k*p*(1-p);sg[t]=sqrt(ga);a[t]=g/sg[t];}
  return tot/log2(142);}
static int TH=1,SUB=0;static double Lk[3];
static double eval(const VD&c,double abort=1e18){double t=0;Lk[0]=Lk[1]=Lk[2]=0;vector<double>R(G.size(),-1);atomic<int>nx{0};vector<thread>T;for(int q=0;q<TH;q++)T.emplace_back([&]{for(int z;(z=nx++)<(int)G.size();)R[z]=runK(G[z],c);});for(auto&x:T)x.join();for(auto&I:G){double r=R[&I-&G[0]];int K=X[I[0]].K;Lk[K<0?2:K?1:0]+=r;t+=r;if(t>abort)return 1e9;}return t;}
static void setup(string al){D=load(al);int N=D.size();lo.assign(N,0);map<int,vector<int>>g;X.clear();for(int i=0;i<N;i++){auto&d=D[i];P p;int S=d.s.size();for(int q=0;q<8;q++)p.s[q]=q<S?d.s[S-1-q]:-1;p.L=d.L;p.u=d.u;p.l=d.l;p.prev=d.prev;p.n=d.node;p.K=d.K;X.push_back(p);g[d.K].push_back(i);}G.clear();for(auto&x:g)if(!SUB||(int)x.second.size()<SUB)G.push_back(x.second);sort(G.begin(),G.end(),[](auto&a,auto&b){return a.size()>b.size();});}
int main(int c,char**v){TH=stoi(arg(c,v,"t","1"));SUB=stoi(arg(c,v,"sub","0"));setup(arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2"));VD C=p0;M0=stod(arg(c,v,"m0","0"));string ps=arg(c,v,"c","");if(ps.size()){stringstream ss(ps);string t;int i=0;while(getline(ss,t,','))C[i++]=stod(t);}
  auto T=chrono::steady_clock::now();auto el=[&]{return chrono::duration<double>(chrono::steady_clock::now()-T).count();};
  double best=eval(C);printf("%.2f E=%.1f L=%.1f M=%.1f t=%.1f nmax=%zu\n",best,Lk[0],Lk[1],Lk[2],el(),G[0].size());fflush(stdout);
  string o=arg(c,v,"o","");if(o.size()){ofstream f(o,ios::binary);f.write((char*)lo.data(),8*lo.size());}
  double tl=stod(arg(c,v,"tl","0"));VD st(C.size(),1.6);int bad=0;
  while(el()<tl&&bad<3){bool any=false;for(size_t j=0;j<C.size()&&el()<tl;j++){if(C[j]==0||st[j]<1.04)continue;bool ok=false;for(double m:{st[j],1/st[j]}){VD x=C;x[j]*=m;double y=eval(x,best);if(y<best-1e-3){best=y;C=x;ok=any=true;if(m<1)st[j]=1/st[j],st[j]=1/st[j];break;}}
      if(!ok)st[j]=sqrt(st[j]);}
    printf("%.2f ",best);for(size_t j=0;j<C.size();j++)printf("%s%.3g",j?",":"",C[j]);printf(" (%.0fs)\n",el());fflush(stdout);bool alive=false;for(double s:st)alive|=s>=1.04;if(!alive)break;}
}
