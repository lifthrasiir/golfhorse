#include "opt.h"
// features in the entry's key style: X.slice(y-j)+(s>>h)+j ; ctx list = JS expressions for j
struct Ctx{const char*n;double c;};
static const vector<Ctx> CX={{"0",1},{"1",1},{"2",1},{"3",1},{"4",1},{"-y",2},{"A-20",4},{"b-9",3},{"A/9-y",5},{"b/2-y",5},{"2-A/9",5},{"1-A/9",5},{"2-b/2",5},{"1-b/2",5},{"b/2-A-9",7},{"A/9-(y>1)-9",11},{"l-99",4},{"A/9-l-1",7},{"b/2-l-1",7},{"-l/99-y",7},{"s2",8},{"s3",8},{"f",6},{"3-A/9",5}};
static vector<vector<int>> cx;static vector<vector<int>> shf;// ctx ids per decision; -1 = guard (feature absent)
static const vector<int> SH={0,1,2,3,4,31};
static void ctxs(const Data&D,bool guard){int N=D.N;auto&y=D.at[8];auto&A=D.at[9];auto&b=D.at[10];auto&a=D.at[11];auto&d=D.at[12];auto&e=D.at[13];auto&l=D.at[7];auto&S=D.at[0];
  static vector<int> four; cx.assign(CX.size(),vector<int>(N));
  for(int i=0;i<N;i++){int Y=y[i]-8,a1=a[i],a2=d[i],a3=e[i],u=A[i],B=b[i]-8;int o2=a1*64+a2,o3=o2*64+a3;auto G=[&](int j,int v){return guard&&j>Y&&Y?-1:v;};
   int k=0;auto P=[&](int v){cx[k++][i]=v;};
   P(0);P(G(1,a1));P(G(2,o2));P(G(3,o3));P(G(4,o3*2+1));P(Y);P(u);P(B);P(u*32+Y);P(B*32+Y);P(G(2,o2*128+u));P(G(1,a1*128+u));P(G(2,o2*4+B));P(G(1,a1*4+B));P(u*4+B);P(u*2+(Y>1));P(l[i]);P(l[i]*128+u);P(l[i]*4+B);P(l[i]*32+Y);P(a2);P(a3);P(D.at[14][i]);P(G(3,o3*128+u));}
 }
struct F1{int c,h;};
static void mkf(const Data&D,F1 f,vector<int>&r){r.resize(D.N);unordered_map<long long,int> M;M.reserve(8192);auto&C=cx[f.c];auto&S=D.at[0];int n=0;for(int i=0;i<D.N;i++){if(C[i]<0){r[i]=-1;continue;}long long k=(long long)C[i]*128+((S[i]-8)>>f.h)+8;auto it=M.emplace(k,n);if(it.second)n++;r[i]=it.first->second;}}
struct Par{double q0=1.2,m0=-1.2,sc=.6931,kq=0;};
static int GM=0;
static double sco(const Data&D,const vector<const vector<int>*>&f,const Par&c,double ab=1e18){int J=f.size();static thread_local vector<vector<array<float,2>>>w;if((int)w.size()<J)w.resize(J);
  for(int j=0;j<J;j++){float q=c.q0+c.kq*j;w[j].assign(D.N+1,{0,q});}double tot=0;const double B=log(142);ab*=B;float sc=c.sc,m0=c.m0;Ks[0]=Ks[1]=Ks[2]=0;
  for(int i=0;i<D.N;i++){float t=m0;array<float,2>*p[48];int n=0;for(int j=0;j<J;j++){int z=(*f[j])[i];if(z<0)continue;p[n]=&w[j][z];t+=(*p[n++])[0];}
    float P=1/(1+expf(-sc*t));int b=D.b[i];double co=-logf(b?P:1-P);tot+=co;int K=D.at[0][i]-8;Ks[K<0?2:K?1:0]+=co/B;if(tot>ab)return 1e9;float g=b-P,h=GM==1?fabsf(g):g*g;for(int j=0;j<n;j++){float&q=(*p[j])[1];q+=h;(*p[j])[0]+=g/q;}}
  return tot/B;}
static string nm(const vector<F1>&f){string s;for(auto&x:f)s+=(s.size()?" ":"")+string(CX[x.c].n)+":"+to_string(x.h);return s;}
static vector<F1> pn(string s){vector<F1>r;stringstream ss(s);string t;while(ss>>t){auto p=t.rfind(':');int c=-1;for(size_t i=0;i<CX.size();i++)if(t.substr(0,p)==CX[i].n)c=i;if(c<0){fprintf(stderr,"bad %s\n",t.c_str());exit(1);}r.push_back({c,stoi(t.substr(p+1))});}return r;}
