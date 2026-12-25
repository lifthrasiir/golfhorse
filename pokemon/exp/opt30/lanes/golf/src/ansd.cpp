// ANS shortest-path encoder for `$>TH?0:$=$*MU+(h=-h/D|0||charCode)`; refill iff x<=th. th constant or "i" (index of next char; Ltot assumed)
// args: trace.bin TH MU D tail tm head maxstates Lchars(total chars before tail incl. head; only for TH=i) [i0]
#include <bits/stdc++.h>
using namespace std;typedef long long ll;typedef unsigned char uc;
struct S{int x;short p,g;short a;int pool;};static int MU,DD;static bool TI=false;static ll T0;static int LT=0;struct Dc{double t,ex;int b,n;};static vector<Dc> E;static const int INF=20000;
struct Nd{int p,c;};static vector<Nd> pool;static bool usepool=false;
static inline ll th(int a){return TI?LT-a:T0;} // a = chars read after this point -> next index = LT-a
static inline bool okf(ll x,ll y,double t,int b){if(x<0)return false;double X=x;bool B=fmod(X,t)<1;if(B!=(bool)b)return false;return b?(ll)(~(int)trunc(-X/t))==y:(ll)trunc(X-X/t)==y;}
static inline ll back(ll y,double t,int b){ll x;if(b)x=(ll)ceil((y+1)*t);else{double q=floor(y/(t-1));x=y+1+(ll)q;}
 if(okf(x,y,t,b))return x;if(okf(x+1,y,t,b))return x+1;if(okf(x-1,y,t,b))return x-1;return -1;}
static inline int cc(int c){return c<128?1:c<2048?2:c>65535||(c>=0xd800&&c<0xe000)?INF:3;}
template<class F>static inline void unread(const S&s,F&&f){
 int r=s.x%MU;auto emit=[&](int v,int np,int cst,int ch){ll y=(ll)s.x-v;if(y<0)return;y/=MU;S w=s;if(ch>=0)w.a++;if(y>th(w.a))return;w.x=y;w.p=np;w.g+=cst;if(usepool&&ch>=0){pool.push_back({s.pool,ch});w.pool=pool.size()-1;}f(w);};
 if(s.p==0){if(r<DD)emit(r,0,cc(r),r);int q=(MU-r);if(q<DD)emit(-q,-q,0,-1);if(r>=1&&r<=3)emit(r,r,0,-1);}
 else if(s.p<0){int lo=-s.p*DD;int c=lo+((r-lo)%MU+MU)%MU;for(;c<lo+DD;c+=MU)if(cc(c)<9)emit(c,0,cc(c),c);}
 else{int lo=s.p*DD;for(int q=lo+(((MU-r)-lo)%MU+MU)%MU;q<lo+DD;q+=MU)if(q<=65535/DD)emit(-q,-q,0,-1);}}
int main(int c,char**v){FILE*f=fopen(v[1],"rb");double z[3];while(fread(z,8,3,f)==3)E.push_back({z[0],z[1]?z[0]:z[0]/(z[0]-1),(int)z[1],(int)z[2]});fclose(f);if(v[2][0]=='i')TI=true;else T0=atof(v[2]);MU=atoi(v[3]);DD=atoi(v[4]);string tail=v[5];int tm=atoi(v[6]);string hs=v[7];size_t MAXS=atof(v[8]);LT=atoi(v[9]);int i0=c>10?atoi(v[10]):0;ll x00=c>11?atoll(v[11]):0;int n=E.size();
 auto isl=[](int ch){return isalpha(ch)||ch=='$'||ch=='_';};LT+=tm;
 vector<pair<int,pair<ll,string>>> starts;{int hl=hs.size();
  function<void(int,ll,int,int,string)> rec=[&](int i,ll x,int r,int k,string got){for(;;){if(i>400)return;if(r<E[i].n&&x<=(TI?i0+k-(k==0&&i0==0):T0)){if(k==hl){starts.push_back({i,{x,got}});return;}
      if(hs[k]!='?'){x=x*MU+(uc)hs[k];got+=hs[k];k++;r++;continue;}
      for(char ch:string("$ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz"))if(got.find(ch)==string::npos)rec(i,x*MU+(uc)ch,r+1,k+1,got+ch);return;}
    double q=floor(x/E[i].t),rr=x-q*E[i].t;if((rr<1)!=(bool)E[i].b)return;x=E[i].b?(ll)q-1:x-(ll)q-1;if(x<0)return;i++;r=0;}};rec(0,x00,0,0,"");}
 // NB with i0=0 the first test is ''>'' (false), x=0 is refilled as well: th>=0 holds
 fprintf(stderr,"starts %zu\n",starts.size());if(starts.empty()){puts("nostart");return 1;}int m0=1<<30;for(auto&s:starts)m0=min(m0,s.first);int hl=hs.size();
 int bestm=0,bestx=0,bestc=INF;string besth;
 for(int pass=0;pass<2;pass++){usepool=pass;vector<S> A,B;map<int,vector<S>> late;long cnt=0,work=0;auto cap=[&](int a){return th(a)*MU+2100+MU;};
 {struct Q{S s;int i,k;};vector<Q> st;for(ll e=0;e*E[n-1].ex*.99<cap(0);e++){st.push_back({S{(int)e,0,0,0,-1},n,0});while(!st.empty()){Q q=st.back();st.pop_back();if(q.k==tm){late[q.i].push_back(q.s);cnt++;continue;}if(n-q.i>300||q.i==0)continue;int i=q.i-1;ll x=back(q.s.x,E[i].t,E[i].b);if(x<=th(q.s.a)||x>=cap(q.s.a))continue;double ex=i?E[i-1].ex:1;
    S s=q.s;s.x=x;auto rec=[&](auto&&self,const S&s,int nd,int k)->void{double lo=(s.x+2.)*ex*1.0001;if(lo>=th(s.a)&&s.x*ex*.9999<cap(s.a)+2*ex)st.push_back({s,i,k});if(lo<th(s.a)||nd==E[i].n)return;
      if(k<tm){int ch=tail[tm-1-k],r=s.x%MU;ll y=s.x/MU;S w=s;w.a++;if(y>th(w.a))return;if(ch=='?'?(isl(r)):r==ch){w.x=y;self(self,w,nd+1,k+1);}}else unread(s,[&](const S&w){self(self,w,nd+1,k);});};rec(rec,s,0,q.k);}}}
 if(!pass)fprintf(stderr,"tail matches %ld\n",cnt);if(late.empty()){puts("notail");return 1;}
 int HB=16;vector<ll> hk(1<<HB,-1);vector<int> hp(1<<HB),used;auto clr=[&]{for(int u:used)hk[u]=-1;used.clear();};auto KEY=[&](const S&s){return ((ll)s.x*1024+s.p+512)*(TI?4096:1)+(TI?s.a:0);};
 auto ins=[&](vector<S>&V,const S&s){if(s.g>=INF)return;for(;;){if(used.size()*2>hk.size()){HB++;hk.assign(1<<HB,-1);hp.assign(1<<HB,0);used.clear();for(size_t a=0;a<V.size();a++){ll k=KEY(V[a]);u_int h=(k*0x9E3779B97F4A7C15ull)>>(64-HB);while(hk[h]>=0)h=(h+1)&((1<<HB)-1);hk[h]=k;hp[h]=a;used.push_back(h);}}
   ll k=KEY(s);u_int h=(k*0x9E3779B97F4A7C15ull)>>(64-HB);while(hk[h]>=0&&hk[h]!=k)h=(h+1)&((1<<HB)-1);if(hk[h]<0){hk[h]=k;hp[h]=V.size();used.push_back(h);V.push_back(s);}else if(s.g<V[hp[h]].g)V[hp[h]]=s;return;}};
 int stp=late.rbegin()->first;for(int i=stp;i>=m0;i--){auto it=late.find(i);if(it!=late.end())for(auto&s:it->second)ins(A,s);
  for(auto&h:starts)if(h.first==i)for(auto&s:A)if(s.x==h.second.first&&s.p==0&&(!TI||LT-s.a==hl+i0)){if(!pass&&s.g<bestc)bestc=s.g,bestm=i,bestx=s.x,besth=h.second.second;
    if(pass&&i==bestm&&s.x==bestx&&s.g==bestc){printf("%d %s\n",bestc,besth.empty()?"-":besth.c_str());for(int p=s.pool;p>=0;p=pool[p].p)printf("%d ",pool[p].c);puts("");return 0;}}
  for(auto&h:starts)if(h.first==i){fprintf(stderr,"START i%d x%lld b%d t%g n%d prev t%g b%d n%d | A %zu\n",i,h.second.first,E[i].b,E[i].t,E[i].n,E[i-1].t,E[i-1].b,E[i-1].n,A.size());long a=0,b=0;for(auto&s:A){if(s.x<=T0)a++;if(s.x<20000)b++;}{map<int,int>P;int near=0;int hh[20]={};for(auto&s:A){if(s.x<=T0)P[s.p]++;if(s.p==0&&abs(s.x-6603)<60)near++;if(s.x<=T0&&!s.p)hh[s.x/400]++;}for(auto&q:P)if(q.second>200)fprintf(stderr,"p%d:%d ",q.first,q.second);fprintf(stderr,"near %d | ",near);for(int z=0;z<20;z++)fprintf(stderr,"%d ",hh[z]);}fprintf(stderr,"le T %ld lt20000 %ld\n",a,b);}if(i==0)break;clr();B.clear();const Dc&e=E[i-1];double ex=i>1?E[i-2].ex:1;bool z0=i==1;for(auto&h:starts)if(h.first==i-1)z0=true;
  for(auto&s0:A){ll x=back(s0.x,e.t,e.b);if(x<=th(s0.a)||x>=cap(s0.a))continue;S s=s0;s.x=x;auto rec=[&](auto&&self,const S&s,int nd)->void{double lo=(s.x+2.)*ex*1.0001;if(z0||(lo>=th(s.a)&&s.x*ex*.9999<cap(s.a)+2*ex))ins(B,s);if((!z0&&lo<th(s.a))||nd==e.n)return;unread(s,[&](const S&w){self(self,w,nd+1);});};rec(rec,s,0);}
  swap(A,B);work+=A.size();
  size_t MX0=MAXS;struct R_{size_t&m,o;~R_(){m=o;}}r_{MAXS,MX0};if(i<m0+2000)MAXS*=12;if(i<m0+500)MAXS=1e9;if(A.size()>MAXS){auto V=[&](const S&s){return s.g*2+(s.p?3:0);};int hist[64]={},mn=1<<30;for(auto&s:A)mn=min(mn,V(s));for(auto&s:A)hist[min(63,V(s)-mn)]++;int q=0,cu=0;while(q<63&&cu+hist[q]<=(int)MAXS)cu+=hist[q++];size_t w=0;double keep=(MAXS-cu)/(double)max(1,hist[q]);static uint32_t rs=1;
    for(auto&s:A){int d=V(s)-mn;if(d<q||(d==q&&(rs=rs*1664525u+1013904223u)/4294967296.<keep))A[w++]=s;}A.resize(w);clr();B.clear();for(auto&s:A)ins(B,s);swap(A,B);}
  if(!pass&&i%10000==0){int mn=INF,mx=0,a0=9999,a1=0;for(auto&s:A)mn=min<int>(mn,s.g),mx=max<int>(mx,s.g),a0=min<int>(a0,s.a),a1=max<int>(a1,s.a);fprintf(stderr,"i %d states %zu cost %d..%d chars %d..%d\n",i,A.size(),mn,mx,a0,a1);}if(A.empty())break;}
 if(!pass){int a0=9999,a1=0,mn=INF;for(auto&s:A)a0=min<int>(a0,s.a),a1=max<int>(a1,s.a),mn=min<int>(mn,s.g);fprintf(stderr,"work %ld at start %zu (min cost %d, chars %d..%d) best %d\n",work,A.size(),mn,a0,a1,bestc);if(bestc>=INF){puts("none");return 1;}}}
}
