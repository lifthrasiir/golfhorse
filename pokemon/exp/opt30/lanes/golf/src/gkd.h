// general scorer: contexts are arbitrary j(y,A,l,b); y=-1 / A=NaN / l=-1 mean undefined. JS semantics of slice(y-j) or slice(-j)
#include "m.h"
struct GM{int al[35];static const int HS=1<<18;struct alignas(32) C{u64 k;double w,q;long g;};vector<C> hc;double CDv=6;bool o4=false;u64 SF[64][5];int gen=0;
 typedef function<double(double,double,double,bool)> J;vector<J> js;bool neg=false,gd=true;double r1=0,mp=1;double ry=0,c00=2,c01=2,t0=2,cu=1.8,cb=1;int ms=4;double bits,prod=1,lim=1e18;int cnt=0;bool b;
 double A0=NAN;const double*AT=nullptr;function<double(double,double)> nx;struct D3{int b;double t;int n;};vector<D3>*tr=nullptr;int nl=1<<30;int P[40];
 GM():hc(HS,C{0,0,0,0}){double N=NAN;js={[](double y,double A,double l,bool b){return (l!=l?-1:-l-1)/9-A;},[](double y,double,double,bool){return y!=y?-1:-y-1;},[](double,double,double,bool){return 3.;},[](double,double,double,bool){return 2.;},[](double,double,double,bool){return 1.;},[](double y,double,double,bool){return -y;}};
  nx=[](double A,double l){return (double)(((int)(A!=A?0:3*A)%9)^(int)(l<7));};}
 void set(const string&a){auto v=cps(a);for(int i=0;i<35;i++)al[i]=find(SY.begin(),SY.end(),v[i])-SY.begin();}
 string get(){string r;for(int i=0;i<35;i++)r+=SY[al[i]];return r;}
 inline int cell(u64 k,bool root){u32 h=(k*0x9E3779B97F4A7C15ull)>>46;for(;;h=(h+1)&(HS-1)){C&c=hc[h];if(c.g!=gen){c.g=gen;c.k=k;c.w=root?c00-ry:c00;c.q=root?c01+r1:c01;return h;}if(c.k==k)return h;}}
 static inline u64 mk(u64 sf,int K,bool Ku,double j){u64 jb;memcpy(&jb,&j,8);u64 key=(sf*0x100000001B3ull+(Ku?77:K+200))*0xD6E8FEB86659FD93ull^(jb*0xCA5A826395121157ull);return key^key>>29;}
 inline void dec(int y,double A,double l,int K,bool Ku,int bit){extern int WI;if(cnt==WI){printf("prefix ");for(int i=0;i<y;i++)printf("%s",SY[P[i]].c_str());printf(" A%g l%g K%d Ku%d\n",A,l,K,Ku);}if(cnt++>=nl){bits=1e99;return;}int id[8],n=0;double t=t0;const u64*S=SF[y];auto add=[&](u64 k){int h=cell(k,!y);id[n++]=h;t*=hc[h].w/hc[h].q;};
  double cj=(l!=l?-1:-l-1)*CDv-A;u64 cs=7;if(cj!=cj)cj=1e300;else if(-cj<y)for(int i=(int)-cj;i<y;i++)cs=cs*41+P[i]+1;
  // positive class j never occurs for the rules used here (A>=0)
  add(mk(cs,K,Ku,cj));add(mk(7,K,Ku,-(y+1)));if(!y||y>=3||!gd)add(mk(S[3],K,Ku,3));if(!y||y>=2||!gd)add(mk(S[2],K,Ku,2));if(y&&P[y-1]==34&&!Ku&&K>0&&K<10)add(mk(7,20+K,false,1));else if(y&&P[y-1]==29&&!Ku&&K>0&&((K-1)&((1<<ms)-1))==0)add(mk(7,-(((K-1)>>ms)+1),false,1));else add(mk(S[1],K,Ku,1));add(mk(7,K,Ku,y?-y:1e300));if(o4&&(!y||y>=4||!gd))add(mk(S[4],K,Ku,4));
  t+=1;double p=1/t;if((bit?p:1-p)<mp)mp=bit?p:1-p;prod*=bit?p:1-p;if(prod<1e-200||(cnt&63)==0){bits-=log(prod);prod=1;}if(tr)tr->push_back({bit,t,n});double u=cu/t;for(int k=0;k<n;k++){C&c=hc[id[k]];if(bit)c.q+=1;else c.w+=u;}b=bit;}
 void F(int nd,int y,double A){for(int k=0;k<5;k++){u64 h=7;for(int i=max(0,y-k);i<y;i++)h=h*41+P[i]+1;SF[y][k]=h;}const TN&T=TR[nd];int last=-1;for(int l=34;l>0;l--)if(T.c[al[l]]>=0){last=l;break;}
  for(int l=0;;l++){double L=l?l:NAN;int bt=l?T.c[al[l]]>=0:T.w;dec(y,A,L,l,!l,bt);if(bt){if(l){P[y]=al[l];F(T.c[al[l]],y+1,AT?AT[T.c[al[l]]]:nx(A,l));}int m=l<last;dec(y,A,L,(~l)>>ms,false,m);if(!m)return;}if(bits>lim)return;}}
 double run(){gen++;cnt=0;mp=1;bits=0;b=0;prod=1;F(0,0,A0);if(bits<1e90)bits-=log(prod);prod=1;return bits/log(142.);}
};
