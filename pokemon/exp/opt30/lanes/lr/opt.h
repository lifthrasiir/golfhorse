#include "../sim.h"
#include <random>
// online diagonal model: t=m0+sum c0 ; p1=1-1/(1+2^t); g=b-p1; c1+=g*g; c0+=g/c1
struct Cfg{string al;int V=7;int uf=0;vector<vector<int>> f;double q0=1.4,m0=-1.5,sc=.6931;double kq=0;};
static const int NA=30;
static const char*AN[NA]={"s","s>>3","s>>2","s/7|0","s<0","s>6","s>0","l","y","A","b","a","d","e","X[0]","l>>2","a>6","y>1","r","z","n","p","d>6","s>>1","l>>1","a>>2","a>>3","d>>2","d>>3","P"};
static const double AC[NA]={1,4,4,5,3,3,3,1,1,1,1,1,1,1,4,4,3,3,4,4,2,2,3,4,4,4,4,4,4,2};
static double fcost(const vector<int>&f){double c=2;for(int a:f)c+=AC[a]+1;return c;}
static string fname(const vector<int>&f){string s="[";for(size_t i=0;i<f.size();i++)s+=(i?",":"")+string(AN[f[i]]);return s+"]";}
static int ustep(int uf,int u,int l,int V){int c=l<V;switch(uf){case 0:return (3*u%9)^c;case 1:return (2*u&6)|c;case 2:return (2*u&14)|c;case 3:return (4*u&12)|(l>>3);case 4:return (4*u&60)|(l>>3);case 5:return (8*u&56)|(l>>2);case 6:return (3*u%27)^c;case 7:return (2*u&2)|c;case 8:return u+c;case 9:return (3*u%9)^(l<V?1:0);}return 0;}
struct Data{int N=0;vector<int> at[NA];vector<char>b;};
static vector<vector<string>> words_;static vector<vector<string>> LU;
static int ucls;
static void walk2(Trie*t,VI&s,int u,int V,int uf,Data&o,int nl){
  int l=-1,left=t->c.size(),prev=-1;int S=s.size();auto g=[&](int q){return q<=S?s[S-q]:-1;};int nb=0;
  auto rec=[&](int K,int bit){int a=g(1),d=g(2),e=g(3);int v[NA]={K,K>>3,K>>2,(int)(K/7),K<0,K>6,K>0,l,S,u,o.N?o.b[o.N-1]:2,a,d,e,S?s[0]:-1,l>>2,a>6,S>1,K>=0&&K==a,K>=0&&K==d,nb,prev,d>6,K>>1,l>>1,a>>2,a>>3,d>>2,d>>3,prev<0};
    for(int i=0;i<NA;i++)o.at[i].push_back(v[i]+8);o.b.push_back(bit);o.N++;};
  for(;;){l++;bool b=t->c.count(l);rec(l,b);if(!b)continue;nb++;if(l){s.push_back(l);walk2(t->c[l],s,ustep(uf,u==99?0:u,l,V),V,uf,o,nl);s.pop_back();}left--;prev=l;rec((~l)>>3,left>0);if(!left)break;}}
static vector<vector<string>>&WS(){static vector<vector<string>>w;if(w.empty()){ifstream f("/home/user/entry2/pokemon/pokemon.txt");string s;while(getline(f,s))if(s.size())w.push_back(cps(s));}return w;}
static void build(const Cfg&c,Data&o){auto A=cps(c.al);static unordered_map<string,int>id;for(size_t i=0;i<A.size();i++)id[A[i]]=i;
  static vector<Trie> pool;pool.clear();pool.resize(4000);int np=1;for(auto&w:WS()){Trie*t=&pool[0];for(auto&x:w){Trie*&q=t->c[id[x]];if(!q)q=&pool[np++];t=q;}t->c[0]=nullptr;}
  o.N=0;o.b.clear();for(auto&a:o.at)a.clear();VI s;walk2(&pool[0],s,99,c.V,c.uf,o,0);}
static void feat(const Data&D,const vector<int>&f,vector<int>&r){r.assign(D.N,0);static thread_local vector<int> tab;static thread_local vector<int> stamp;static thread_local int st=0;int mx=1;for(int i=0;i<D.N;i++)r[i]=0;
  for(int a:f){const int*v=D.at[a].data();int R=a==9?108:64;if((size_t)mx*R>stamp.size()){stamp.assign((size_t)mx*R,0);tab.assign((size_t)mx*R,0);st=0;}st++;int n=0;for(int i=0;i<D.N;i++){int k=r[i]*R+v[i];if(stamp[k]!=st)stamp[k]=st,tab[k]=n++;r[i]=tab[k];}mx=n;}}
static double Ks[3];
static double score(const Data&D,const vector<const vector<int>*>&f,const Cfg&c,double ab=1e18){int J=f.size();static thread_local vector<vector<array<float,2>>>w;if((int)w.size()<J)w.resize(J);
  for(int j=0;j<J;j++){float q=c.q0+c.kq*j;w[j].assign(D.N+1,{0,q});}double tot=0;const double B=log(142);ab*=B;float sc=c.sc,m0=c.m0;Ks[0]=Ks[1]=Ks[2]=0;
  for(int i=0;i<D.N;i++){float t=m0;array<float,2>*p[48];for(int j=0;j<J;j++){p[j]=&w[j][(*f[j])[i]];t+=(*p[j])[0];}
    float P=1/(1+expf(-sc*t));int b=D.b[i];double co=-logf(b?P:1-P);tot+=co;int K=D.at[0][i]-8;Ks[K<0?2:K?1:0]+=co/B;if(tot>ab)return 1e9;float g=b-P,h=g*g;for(int j=0;j<J;j++){float&q=(*p[j])[1];q+=h;(*p[j])[0]+=g/q;}}
  return tot/B;}
static double full(const Cfg&c,Data&D,vector<vector<int>>&st,double ab=1e18){build(c,D);st.resize(c.f.size());vector<const vector<int>*>p;for(size_t j=0;j<c.f.size();j++)feat(D,c.f[j],st[j]),p.push_back(&st[j]);return score(D,p,c,ab);}
static vector<int> pf(string s){vector<int>r;stringstream ss(s);string t;while(getline(ss,t,'+')){int k=-1;for(int i=0;i<NA;i++)if(t==AN[i])k=i;if(k<0){fprintf(stderr,"bad atom %s\n",t.c_str());exit(1);}r.push_back(k);}return r;}
static vector<vector<int>> pfs(string s){vector<vector<int>>r;stringstream ss(s);string t;while(getline(ss,t,','))r.push_back(pf(t));return r;}
static string fsS(const vector<vector<int>>&f){string s;for(auto&x:f){if(s.size())s+=",";for(size_t i=0;i<x.size();i++)s+=(i?"+":"")+string(AN[x[i]]);}return s;}
