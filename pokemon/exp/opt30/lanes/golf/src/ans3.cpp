// ANS shortest-path encoder for the refill h=-h/D|0||charCode, $=$*MU+h.
// args: trace.bin T MU D tail tm mode [maxstates] ; mode x0=N or head=STR('?'=letter)
#include <bits/stdc++.h>
using namespace std;typedef long long ll;typedef unsigned char uc;
struct S{int x;short p,g;int pool;};static ll T_,cap;static int MU,DD;struct Dc{double t,ex;int b,n;};static vector<Dc> E;static const int INF=20000;
struct Nd{int p,c;};static vector<Nd> pool;static bool usepool=false;
static inline ll back(ll y,double t,int b){const double ep=1e-7;if(b){double z=(y+1)*t;ll x=(ll)ceil(z);double r=x-z;if(r<ep||r>1-ep)return y+1==0?0:-1;return x;}
 double u=t-1;double q=floor(y/u),e=y-q*u;if(y&&(e<ep*u||e>u*(1-ep)))return -1;return (ll)(y+1+q);}
static inline int cc(int c){return c<128?1:c<2048?2:c>65535||(c>=0xd800&&c<0xe000)?INF:3;}
template<class F>static inline void unread(const S&s,F&&f){ // f(S after unread) ; s.x state after refill
 int r=s.x%MU;auto emit=[&](int v,int np,int cst,int ch){ll y=(ll)s.x-v;if(y<0)return;y/=MU;if(y>=T_)return;S w=s;w.x=y;w.p=np;w.g+=cst;if(usepool&&ch>=0){pool.push_back({s.pool,ch});w.pool=pool.size()-1;}f(w);};
 if(s.p==0){if(r<DD)emit(r,0,cc(r),r);int q=(MU-r);if(q<DD)emit(-q,-q,0,-1);if(q==MU&&0)emit(0,0,0,-1);if(r>=1&&r<=3)emit(r,r,0,-1);}
 else if(s.p<0){int lo=-s.p*DD;int c=lo+((r-lo)%MU+MU)%MU;for(;c<lo+DD;c+=MU)if(cc(c)<9)emit(c,0,cc(c),c);}
 else{int lo=s.p*DD;for(int q=lo+(((MU-r)-lo)%MU+MU)%MU;q<lo+DD;q+=MU)if(q<=65535/DD)emit(-q,-q,0,-1);}}
int main(int c,char**v){FILE*f=fopen(v[1],"rb");double z[3];while(fread(z,8,3,f)==3)E.push_back({z[0],z[1]?z[0]:z[0]/(z[0]-1),(int)z[1],(int)z[2]});fclose(f);T_=atof(v[2]);MU=atoi(v[3]);DD=atoi(v[4]);string tail=v[5];int tm=atoi(v[6]);string mode=v[7];size_t MAXS=c>8?atof(v[8]):1e9;cap=T_*MU+2048;int n=E.size();if(cap>2147480000)cap=2147480000;
 auto isl=[](int ch){return isalpha(ch)||ch=='$'||ch=='_';};
 vector<pair<int,pair<ll,string>>> starts;if(mode[0]=='x')starts.push_back({0,{atoll(mode.c_str()+3),""}});else{string hs=mode.substr(5);int hl=hs.size();
  function<void(int,ll,int,int,string)> rec=[&](int i,ll x,int r,int k,string got){for(;;){if(i>400)return;if(r<E[i].n&&x<T_){if(k==hl){starts.push_back({i,{x,got}});return;}
      if(hs[k]!='?'){x=x*MU+(uc)hs[k];got+=hs[k];k++;r++;continue;}
      for(char ch:string("$ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz"))if(got.find(ch)==string::npos)rec(i,x*MU+(uc)ch,r+1,k+1,got+ch);return;}
    double q=floor(x/E[i].t),rr=x-q*E[i].t;if((rr<1)!=(bool)E[i].b)return;x=E[i].b?(ll)q-1:x-(ll)q-1;if(x<0)return;i++;r=0;}};rec(0,0,0,0,"");}
 fprintf(stderr,"starts %zu\n",starts.size());if(starts.empty()){puts("nostart");return 1;}int m0=1<<30;for(auto&s:starts)m0=min(m0,s.first);
 int bestm=0,bestx=0,bestc=INF;string besth;
 for(int pass=0;pass<2;pass++){usepool=pass;vector<S> A,B;map<int,vector<S>> late;long cnt=0,work=0;
 {struct Q{S s;int i,k;};vector<Q> st;for(ll e=0;e*E[n-1].ex*.99<cap;e++){st.push_back({S{(int)e,0,0,-1},n,0});while(!st.empty()){Q q=st.back();st.pop_back();if(q.k==tm){late[q.i].push_back(q.s);cnt++;continue;}if(n-q.i>300||q.i==0)continue;int i=q.i-1;ll x=back(q.s.x,E[i].t,E[i].b);if(x<T_||x>=cap)continue;double ex=i?E[i-1].ex:1;
    S s=q.s;s.x=x;auto rec=[&](auto&&self,const S&s,int nd,int k)->void{double lo=(s.x+2.)*ex*1.0001;if(lo>=T_&&s.x*ex*.9999<cap+2*ex)st.push_back({s,i,k});if(lo<T_||nd==E[i].n)return;
      if(k<tm){int ch=tail[tm-1-k],r=s.x%MU;ll y=s.x/MU;if(y>=T_)return;if(ch=='?'?(isl(r)):r==ch){S w=s;w.x=y;self(self,w,nd+1,k+1);}}else unread(s,[&](const S&w){self(self,w,nd+1,k);});};rec(rec,s,0,q.k);}}}
 if(!pass)fprintf(stderr,"tail matches %ld\n",cnt);if(late.empty()){puts("notail");return 1;}
 int HB=16;vector<ll> hk(1<<HB,-1);vector<int> hp(1<<HB),used;auto clr=[&]{for(int u:used)hk[u]=-1;used.clear();};
 auto ins=[&](vector<S>&V,const S&s){if(s.g>=INF)return;for(;;){if(used.size()*2>hk.size()){HB++;hk.assign(1<<HB,-1);hp.assign(1<<HB,0);used.clear();for(size_t a=0;a<V.size();a++){ll k=(ll)V[a].x*1024+V[a].p+512;u_int h=(k*0x9E3779B97F4A7C15ull)>>(64-HB);while(hk[h]>=0)h=(h+1)&((1<<HB)-1);hk[h]=k;hp[h]=a;used.push_back(h);}}
   ll k=(ll)s.x*1024+s.p+512;u_int h=(k*0x9E3779B97F4A7C15ull)>>(64-HB);while(hk[h]>=0&&hk[h]!=k)h=(h+1)&((1<<HB)-1);if(hk[h]<0){hk[h]=k;hp[h]=V.size();used.push_back(h);V.push_back(s);}else if(s.g<V[hp[h]].g)V[hp[h]]=s;return;}};
 int stp=late.rbegin()->first;for(int i=stp;i>=m0;i--){auto it=late.find(i);if(it!=late.end())for(auto&s:it->second)ins(A,s);
  for(auto&h:starts)if(h.first==i)for(auto&s:A)if(s.x==h.second.first&&s.p==0){if(!pass&&s.g<bestc)bestc=s.g,bestm=i,bestx=s.x,besth=h.second.second;
    if(pass&&i==bestm&&s.x==bestx&&s.g==bestc){printf("%d %s\n",bestc,besth.empty()?"-":besth.c_str());for(int p=s.pool;p>=0;p=pool[p].p)printf("%d ",pool[p].c);puts("");return 0;}}
  if(i==0)break;clr();B.clear();const Dc&e=E[i-1];double ex=i>1?E[i-2].ex:1;bool z0=i==1;
  for(auto&s0:A){ll x=back(s0.x,e.t,e.b);if(x<T_||x>=cap)continue;S s=s0;s.x=x;auto rec=[&](auto&&self,const S&s,int nd)->void{double lo=(s.x+2.)*ex*1.0001;if(z0||(lo>=T_&&s.x*ex*.9999<cap+2*ex))ins(B,s);if((!z0&&lo<T_)||nd==e.n)return;unread(s,[&](const S&w){self(self,w,nd+1);});};rec(rec,s,0);}
  swap(A,B);work+=A.size();
  if(A.size()>MAXS){vector<int> vs;for(auto&s:A)vs.push_back(s.g*2+(s.p?3:0));nth_element(vs.begin(),vs.begin()+MAXS,vs.end());int th=vs[MAXS];size_t w=0;for(auto&s:A)if(s.g*2+(s.p?3:0)<th)A[w++]=s;if(w>MAXS/4){A.resize(w);clr();B.clear();for(auto&s:A)ins(B,s);swap(A,B);}}
  if(!pass&&i%5000==0){int mn=INF,mx=0;for(auto&s:A)mn=min<int>(mn,s.g),mx=max<int>(mx,s.g);fprintf(stderr,"i %d states %zu cost %d..%d\n",i,A.size(),mn,mx);}if(A.empty())break;}
 if(!pass){fprintf(stderr,"work %ld at start %zu best %d\n",work,A.size(),bestc);if(bestc>=INF){puts("none");return 1;}}}
}
