// rd dump.bin T K ndec : reads "id M form a b K" lines; backward beam cost with a generic reader digit chain. prints bytes per ndec decisions
#include <bits/stdc++.h>
using namespace std;typedef long long ll;typedef unsigned long long u64;struct Dc{double t,ex;int b,n;};
static inline bool okf(ll x,ll y,double t,int b){if(x<0)return false;double X=x;bool B=fmod(X,t)<1;if(B!=(bool)b)return false;return b?(ll)(~(int)trunc(-X/t))==y:(ll)trunc(X-X/t)==y;}
static inline ll back(ll y,double t,int b){ll x;if(b)x=(ll)ceil((y+1)*t);else{double q=floor(y/(t-1));x=y+1+(ll)q;}if(okf(x,y,t,b))return x;if(okf(x+1,y,t,b))return x+1;if(okf(x-1,y,t,b))return x-1;return -1;}
static inline int cc(int c){return c==13?99:c<128?1:c<2048?2:(c>=0xd800&&c<0xe000)?99:3;}
int main(int c,char**v){FILE*f=fopen(v[1],"rb");double z[3];vector<Dc> E;while(fread(z,8,3,f)==3)E.push_back({z[0],z[1]?z[0]:z[0]/(z[0]-1),(int)z[1],(int)z[2]});double T=atof(v[2]);int MAXS=atoi(v[3]),nd=atoi(v[4]);double keepcut=c>5?atof(v[5]):1e9;
 int e1=E.size()-3000,e0=max(1,e1-nd);double ent=0;for(int i=e0;i<e1;i++)ent+=log(E[i].ex);
 string form;int M,K;double a,b;while(cin>>M>>form>>a>>b>>K){
  auto F=[&](ll h)->ll{double x=h,r;if(form=="neg")r=-x/a;else if(form=="not")r=double(~(int)h)/a;else if(form=="half")r=b-x/a;else if(form=="mod")r=fmod(-x/a,b);else if(form=="mod2")r=-fmod(x,b)/a;else if(form=="shr")return -h>>(int)a;else if(form=="mul")r=-x*a;else if(form=="abs")r=-fabs(x)/a;else if(form=="divX")r=-x/a+b;else r=0;return (ll)(int)r;};
  // graph of digit values. fresh values: c+K. 
  struct V{int v,cost;};unordered_map<int,vector<vector<V>>> pre; // P -> residue -> candidates (cost>=1 fresh, 0 pending)
  unordered_map<int,int> pen;set<int> img;bool bad=false;auto addv=[&](int P,int v,int cost){auto&q=pre[P];if(q.empty())q.resize(M);int r=((v%M)+M)%M;auto&w=q[r];for(auto&u:w)if(u.v==v&&(u.cost>0)==(cost>0)){return;}w.push_back({v,cost});};
  for(int ch=0;ch<65536;ch++){int co=cc(ch);if(co>9)continue;int h=ch+K;addv(F(h),h,co);ll x=F(h);int d=0;while(x){d++;if(d>6){bad=true;break;}auto it=pen.find(x);int rem=0;{ll y=x;(void)y;}int pn=co-d;if(it==pen.end()||it->second>pn)pen[x]=pn;img.insert(x);x=F(x);}if(bad)break;}
  if(bad){continue;}for(int x:img)addv(F(x),x,0);
  for(auto&p:pre)for(auto&w:p.second){sort(w.begin(),w.end(),[&](const V&x,const V&y){int cx=x.cost?x.cost:1+pen[x.v],cy=y.cost?y.cost:1+pen[y.v];return cx<cy;});}
  const double L=log(144.);struct S{int x,p;double g;};vector<S> A,B;mt19937 rg(1);double cap=T*M+T;for(int i=0;i<2000;i++)A.push_back({(int)(T*exp((rg()%1000)/1000.*log(M*1.))),0,0});for(auto&s:A)s.g=0;
  auto val=[&](const S&s){return s.g*L+log(s.x+1.)+(s.p?pen[s.p]*L*.95:0);};double v0=1e18;for(auto&s:A)v0=min(v0,val(s));double lx=log(T)+L/2;bool dead=false;
  for(int i=e1;i>e0;i--){const Dc&e=E[i-1];double ex=E[i-2>=0?i-2:0].ex;B.clear();for(auto&s0:A){ll x=back(s0.x,e.t,e.b);if(x<=T||x>=cap)continue;auto rec=[&](auto&&self,S s,int nd)->void{double lo=(s.x+2.)*ex*1.0001;if(lo<T)return;if(s.x*ex*.9999<cap+2*ex)B.push_back(s);if(nd==e.n)return;auto it=pre.find(s.p);if(it==pre.end())return;auto&w=it->second[s.x%M];int k=0;for(auto&u:w){ll y=(ll)s.x-u.v;if(y<0)continue;y/=M;if(y>T)continue;S n{(int)y,u.cost?0:u.v,s.g+u.cost};self(self,n,nd+1);if(++k>=6)break;}};rec(rec,S{(int)x,s0.p,s0.g},0);}
   if(B.empty()){dead=true;break;}
   if((int)B.size()>MAXS){sort(B.begin(),B.end(),[](const S&x,const S&y){return x.x!=y.x?x.x<y.x:x.p!=y.p?x.p<y.p:x.g<y.g;});B.erase(unique(B.begin(),B.end(),[](const S&x,const S&y){return x.x==y.x&&x.p==y.p;}),B.end());if((int)B.size()>MAXS){vector<pair<double,int>> q(B.size());for(size_t k=0;k<B.size();k++)q[k]={val(B[k]),(int)k};nth_element(q.begin(),q.begin()+MAXS,q.end());A.clear();for(int k=0;k<MAXS;k++)A.push_back(B[q[k].second]);continue;}}swap(A,B);}
  if(dead)continue;double m=1e18;for(auto&s:A)m=min(m,val(s));double r=(m-lx)/ent; // bytes*L per nat
  double full=2268.5*(log(142.))*r/L; if(full<keepcut){printf("%.2f M%d %s a%g b%g K%d\n",full,M,form.c_str(),a,b,K);fflush(stdout);}}
}
