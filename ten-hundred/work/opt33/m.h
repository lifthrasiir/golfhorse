#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;
typedef vector<double> V;
struct Node{int ch[27];bool w;};
static vector<Node> T;static vector<string> words;
static void load(){ifstream f("ten-hundred.txt");string w;T.push_back({});memset(T[0].ch,-1,sizeof T[0].ch);T[0].w=0;while(f>>w){int n=0;for(char c:w){int k=c-'a';if(T[n].ch[k]<0){T[n].ch[k]=T.size();Node x;memset(x.ch,-1,sizeof x.ch);x.w=0;T.push_back(x);}n=T[n].ch[k];}T[n].w=1;}}
struct Dec{int node;int D;bool b;int dep;};           // decision
struct St{int node;string s,a;int dep;};
struct Tr{vector<Dec> d;vector<St> q;string al;};
static int VC=getenv("VC")?atoi(getenv("VC")):5,MS=getenv("MS")?atoi(getenv("MS")):3;static string A0=getenv("A0")?getenv("A0"):"1";
static Tr trace(const string&al){Tr t;t.al=al;t.q.push_back({0,"",A0,0});for(size_t i=0;i<t.q.size();i++){St s=t.q[i];for(int l=0;;l++){bool b=l==0?T[s.node].w:l<=26&&T[s.node].ch[al[l-1]-'a']>=0;t.d.push_back({(int)i,l,b,s.dep});if(!b){if(l>26)break;continue;}if(l)t.q.push_back({T[s.node].ch[al[l-1]-'a'],s.s+al[l-1],s.a+(l>VC?'1':'0'),s.dep+1});bool m=0;for(int k=l+1;k<=26;k++)m|=T[s.node].ch[al[k-1]-'a']>=0;t.d.push_back({(int)i,~l>>MS,m,s.dep});if(!m)break;}}return t;}
// context column: kind '$' or 'A' etc with order j -> feature log(c0/c1)
static string suf(const string&v,double j){int n=v.size();int s=(int)(-j);if(s<0)s=max(0,n+s);else s=min(n,s);return v.substr(s);}
static double envd(const char*n,double d){auto e=getenv(n);return e?atof(e):d;}static double KB=envd("KB",2),PR=envd("PR",3);
static void col(const Tr&t,function<string(const St&)> f,vector<float>&x){x.resize(t.d.size());unordered_map<string,int> id;vector<int> nk(t.q.size());for(size_t i=0;i<t.q.size();i++){auto r=id.emplace(f(t.q[i]),(int)id.size());nk[i]=r.first->second;}
 vector<array<double,2>> c(id.size()*36,{0,0});for(size_t i=0;i<t.d.size();i++){auto&e=t.d[i];double z=pow(KB,e.dep);auto&k=c[nk[e.node]*36+e.D+7];if(k[0]==0)k={z,z/PR};x[i]=log(k[0]/k[1]);k[e.b]+=z;}}
static const double LB=log(142.);
// newton fit; wid[i] group per decision (0..G-1), weights G*n
static double fit(const Tr&t,const vector<vector<float>*>&x,V&w,function<int(const Dec&)> g=nullptr,int G=1){int n=x.size(),K=n*G,N=t.d.size();if((int)w.size()!=K)w.assign(K,.2);
 auto cost=[&](const V&w){double c=0;for(int r=0;r<N;r++){int o=g?g(t.d[r])*n:0;double z=0;for(int i=0;i<n;i++)z+=w[o+i]*(*x[i])[r];c+=log1p(exp(t.d[r].b?z:-z));}return c/LB;};double c=cost(w);
 for(int it=0;it<30;it++){V g_(K),H(K*K);for(int r=0;r<N;r++){int o=g?g(t.d[r])*n:0;double z=0;for(int i=0;i<n;i++)z+=w[o+i]*(*x[i])[r];double q=1/(1+exp(-z)),d=t.d[r].b?q:q-1,v=q*(1-q);for(int i=0;i<n;i++){double a=(*x[i])[r];g_[o+i]+=d*a;for(int j=0;j<=i;j++)H[(o+i)*K+o+j]+=v*a*(*x[j])[r];}}
  for(int i=0;i<K;i++){H[i*K+i]+=1e-4;for(int j=0;j<i;j++)H[j*K+i]=H[i*K+j];}V y=g_;for(int i=0;i<K;i++)for(int j=i+1;j<K;j++){double f=H[j*K+i]/H[i*K+i];if(f){for(int k=i;k<K;k++)H[j*K+k]-=f*H[i*K+k];y[j]-=f*y[i];}}for(int i=K-1;i>=0;i--){for(int j=i+1;j<K;j++)y[i]-=H[i*K+j]*y[j];y[i]/=H[i*K+i];}
  double st=1,nc;V m(K);for(;;){for(int i=0;i<K;i++)m[i]=w[i]-st*y[i];nc=cost(m);if(nc<=c||st<1e-4)break;st/=2;}w=m;if(c-nc<1e-3){c=nc;break;}c=nc;}return c;}
static double fcost(const Tr&t,const vector<vector<float>*>&x,const V&w){int n=x.size(),N=t.d.size();double c=0;for(int r=0;r<N;r++){double z=0;for(int i=0;i<n;i++)z+=w[i]*(*x[i])[r];c+=log1p(exp(t.d[r].b?z:-z));}return c/LB;}
