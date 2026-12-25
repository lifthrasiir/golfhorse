// ANS shortest-path encoder. args: trace.bin T MU H OFF tail tm mode ; mode "x0=N" (payload starts with state N) or "head=STR" (forced first chars from state 0/x0, '?' = any letter)
// backward DP over (decision,state) keeping the cheapest payload suffix per state; branches on digit 0/MU and on the number of refills.
#include <bits/stdc++.h>
using namespace std;typedef long long ll;typedef unsigned char uc;
struct S{int x;short g[6];uc d[5];int pool;};static ll T_,cap;static int MU,H,OFF;struct Dc{double t;int b,n;};static vector<Dc> E;
static const int INF=20000;
static inline int c1(int d){int v=d-OFF;return d>0&&v>=0&&v<128?1:INF;}
static inline int c2(int d0,int d1){if(d1<=0)return INF;int v=d1*H+d0-OFF;return v<128?INF:v<2048?2:3;}
static inline int c3(int a,int b,int c){if(c<=0)return INF;int v=(c*H+b)*H+a-OFF;return v>65535||(v>=0xd800&&v<0xe000)?INF:3;}
static inline int c6(int a,int b,int c,int d,int e,int f){if(c!=2&&c!=3)return INF;int v=(c*H+b)*H+a-OFF;if(v<0xd800||v>=0xdc00)return INF;int w=(f*H+e)*H+d-OFF;return w>=0xdc00&&w<0xe000?4:INF;}
struct Nd{int p;uc d;};static vector<Nd> pool;static bool usepool=false;
static inline void push(S&s,int d){int b=min({s.g[0]+c1(d),s.g[1]+c2(d,s.d[0]),s.g[2]+c3(d,s.d[0],s.d[1]),s.g[5]+c6(d,s.d[0],s.d[1],s.d[2],s.d[3],s.d[4]),INF});
 for(int k=5;k>0;k--)s.g[k]=s.g[k-1];s.g[0]=b;for(int k=4;k>0;k--)s.d[k]=s.d[k-1];s.d[0]=d;if(usepool){pool.push_back({s.pool,(uc)d});s.pool=pool.size()-1;}}
static inline int val(const S&s){return min(min<int>(s.g[0]*2,s.g[1]*2+1),s.g[2]*2+2);}
static inline ll back(ll y,double t,int b){const double ep=1e-7;if(b){double z=(y+1)*t;ll x=(ll)ceil(z);double r=x-z;if(r<ep||r>1-ep)return y+1==0?0:-1;return x;}
 double u=t-1;double q=floor(y/u),e=y-q*u;if(y&&(e<ep*u||e>u*(1-ep)))return -1;return (ll)(y+1+q);}
int main(int c,char**v){FILE*f=fopen(v[1],"rb");double z[3];while(fread(z,8,3,f)==3)E.push_back({z[0],(int)z[1],(int)z[2]});fclose(f);T_=atof(v[2]);MU=atoi(v[3]);H=atoi(v[4]);OFF=atoi(v[5]);string tail=v[6];int tm=atoi(v[7]);string mode=v[8];cap=T_*MU+H-MU;int n=E.size();size_t MAXS=c>9?atof(v[9]):1e9;
 auto okc=[&](char ch,int d){if(ch=='?')return (d>=65+OFF&&d<=90+OFF)||(d>=97+OFF&&d<=122+OFF)||d==36+OFF||d==95+OFF;return d==(uc)ch+OFF;};
 // forward from head
 vector<pair<int,pair<ll,string>>> starts; // decision index m, state x before its (remaining) refill, head
 int hl=0;if(mode[0]=='x')starts.push_back({0,{atoll(mode.c_str()+3),""}});else{string hs=mode.substr(5);hl=hs.size();
  function<void(int,ll,int,int,string)> rec=[&](int i,ll x,int r,int k,string got){ // decision i, r refills done
   for(;;){ if(i>400)return; if(r<E[i].n&&x<T_){ if(k==hl){starts.push_back({i,{x,got}});return;}
      if(hs[k]!='?'){x=x*MU+((uc)hs[k]+OFF);got+=hs[k];k++;r++;continue;}
      for(char ch:string("$ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz"))if(got.find(ch)==string::npos)rec(i,x*MU+(uc)ch+OFF,r+1,k+1,got+ch);return;}
    double q=floor(x/E[i].t),rr=x-q*E[i].t;if((rr<1)!=(bool)E[i].b)return;x=E[i].b?(ll)q-1:x-(ll)q-1;if(x<0)return;i++;r=0;}};
  rec(0,0,0,0,"");}
 fprintf(stderr,"starts %zu\n",starts.size());if(starts.empty()){puts("nostart");return 1;}
 vector<int> stamp(cap+1,-1),pos(cap+1);
 for(int pass=0;pass<2;pass++){usepool=pass;static int bestm,bestx,bestc=INF;static string besth;
 vector<S> A,B;map<int,vector<S>> late; // states whose tail matching ended at a later index
 auto expand=[&](const S&s,int i,auto&&sink){const Dc&e=E[i];ll x=back(s.x,e.t,e.b);if(x<T_||x>=cap)return;double ex=i?(E[i-1].b?E[i-1].t:E[i-1].t/(E[i-1].t-1)):1;
   auto rec=[&](auto&&self,S q,ll x,int nd)->void{double lo=(x+2)*ex*1.0001;if(i&&lo>=T_&&x*ex*.9999<cap+ex*2){q.x=x;sink(q);}if(!i){q.x=x;sink(q);}if((i&&lo<T_)||nd==e.n)return;
     int d=x%MU;ll y=x/MU;if(y>=T_)return;S w=q;push(w,d);if(d||1)self(self,w,y,nd+1);for(int d2=d+MU;d2<H&&y>0;d2+=MU){w=q;push(w,d2);self(self,w,y-1,nd+1);} };
   S q=s;rec(rec,q,x,0);};
 S s0;memset(&s0,0,sizeof s0);for(int k=1;k<6;k++)s0.g[k]=INF;s0.pool=-1;
 // phase 1: tail
 {struct Q{S s;int i,k;};vector<Q> st;long cnt=0;double ex=E[n-1].b?E[n-1].t:E[n-1].t/(E[n-1].t-1);for(ll e=0;e*ex*.99<cap;e++){S s=s0;s.x=e;st.push_back({s,n,0});while(!st.empty()){Q q=st.back();st.pop_back();if(q.k==tm){late[q.i].push_back(q.s);cnt++;continue;}if(n-q.i>300||q.i==0)continue;
     const Dc&e=E[q.i-1];ll x=back(q.s.x,e.t,e.b);if(x<T_||x>=cap)continue;int i=q.i-1;double ex=i?(E[i-1].b?E[i-1].t:E[i-1].t/(E[i-1].t-1)):1;
     function<void(S,ll,int,int)> rec=[&](S s,ll x,int nd,int k){double lo=(x+2)*ex*1.0001;if(lo>=T_&&x*ex*.9999<cap+2*ex){Q z{s,i,k};z.s.x=x;st.push_back(z);}if(lo<T_||nd==e.n)return;int d=x%MU;ll y=x/MU;if(y>=T_)return;for(int d2=d;d2<H;d2+=MU){if(d2>d&&y==0)break;ll yy=d2>d?y-1:y;if(k<tm){if(okc(tail[tm-1-k],d2))rec(s,yy,nd+1,k+1);}else{S w=s;push(w,d2);rec(w,yy,nd+1,k);}}};rec(q.s,x,0,q.k);}}
  if(!pass)fprintf(stderr,"tail matches %ld\n",cnt);}
 int st=late.empty()?-1:late.rbegin()->first;int m0=1<<30;for(auto&s:starts)m0=min(m0,s.first);long work=0;
 auto check=[&](int i,const S&s){ // s = state before refills of decision i (i.e. output of i-1)
  for(auto&h:starts)if(h.first==i&&h.second.first==s.x&&s.g[0]<bestc&&!pass){bestc=s.g[0];bestm=i;bestx=s.x;besth=h.second.second;}
  if(pass&&i==bestm&&s.x==bestx&&s.g[0]==bestc){printf("%d %s\n",bestc,besth.empty()?"-":besth.c_str());for(int p=s.pool;p>=0;p=pool[p].p)printf("%d ",pool[p].d);puts("");exit(0);}};
 // unread helper for head: starts give state before a refill in the middle of decision m, equal to a chain state
 vector<S> tmp;for(int i=st;i>=m0;i--){ auto it=late.find(i);if(it!=late.end())for(auto&s:it->second){int x=s.x;if(stamp[x]!=i+pass*1000000){stamp[x]=i+pass*1000000;pos[x]=A.size();A.push_back(s);}else if(val(s)<val(A[pos[x]]))A[pos[x]]=s;}
  // A: outputs of decision i-1 ... process decision i-1
  bool any=false;for(auto&h:starts)any|=h.first==i;if(any){for(auto&s:A)check(i,s);}
  if(i==0)break;B.clear();int key=i-1+pass*1000000;auto sink=[&](const S&s){int x=s.x;if(x<0||x>cap)return;if(val(s)>=2*INF)return;if(stamp[x]!=key){stamp[x]=key;pos[x]=B.size();B.push_back(s);}else if(val(s)<val(B[pos[x]]))B[pos[x]]=s;};
  for(auto&s:A)expand(s,i-1,sink);swap(A,B);work+=A.size();
  if(A.size()>MAXS){vector<int> vs;for(auto&s:A)vs.push_back(val(s));nth_element(vs.begin(),vs.begin()+MAXS,vs.end());int th=vs[MAXS];size_t w=0;for(auto&s:A)if(val(s)<th)A[w++]=s;A.resize(w);for(size_t k=0;k<w;k++)pos[A[k].x]=k;}
  if(!pass&&i%5000==0)fprintf(stderr,"i %d states %zu\n",i,A.size());if(A.empty()&&late.lower_bound(0)==late.end())break;
 }
 if(!pass){fprintf(stderr,"work %ld at start %zu best %d\n",work,A.size(),bestc);if(bestc>=INF){puts("none");return 1;}}
 fill(stamp.begin(),stamp.end(),-1);}
}
