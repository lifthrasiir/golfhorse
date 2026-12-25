// general scorer: contexts are arbitrary j(y,A,l,b); y=-1 / A=NaN / l=-1 mean undefined. JS semantics of slice(y-j) or slice(-j)
#include "m.h"
struct GM{int al[35];static const int HS=1<<18;vector<u64> hk;vector<int> hg;struct C{double w,q;};vector<C> hc;int gen=0;
 typedef function<double(double,double,double,bool)> J;vector<J> js;bool neg=false,gd=true;double r1=0,mp=1;double ry=0,c00=2,c01=2,t0=2,cu=1.8,cb=1;int ms=4;double bits,lim=1e18;int cnt=0;bool b;
 double A0=NAN;const double*AT=nullptr;function<double(double,double)> nx;struct D3{int b;double t;int n;};vector<D3>*tr=nullptr;int nl=1<<30;int P[40];
 GM():hk(HS),hg(HS,0),hc(HS){double N=NAN;js={[](double y,double A,double l,bool b){return (l!=l?-1:-l-1)/9-A;},[](double y,double,double,bool){return y!=y?-1:-y-1;},[](double,double,double,bool){return 3.;},[](double,double,double,bool){return 2.;},[](double,double,double,bool){return 1.;},[](double y,double,double,bool){return -y;}};
  nx=[](double A,double l){return (double)(((int)(A!=A?0:3*A)%9)^(int)(l<7));};}
 void set(const string&a){auto v=cps(a);for(int i=0;i<35;i++)al[i]=find(SY.begin(),SY.end(),v[i])-SY.begin();}
 string get(){string r;for(int i=0;i<35;i++)r+=SY[al[i]];return r;}
 inline int cell(u64 k,bool root){u32 h=(k*0x9E3779B97F4A7C15ull)>>46;for(;;h=(h+1)&(HS-1)){if(hg[h]!=gen){hg[h]=gen;hk[h]=k;hc[h]={root?c00-ry:c00,root?c01+r1:c01};return h;}if(hk[h]==k)return h;}}
 inline void dec(int y,double A,double l,int K,bool Ku,int bit){if(cnt++>=nl){bits=1e99;return;}int id[12],n=0;double t=t0;double yy=y?y:NAN;
  for(auto&J_:js){double j=J_(yy,A,l,b);if(gd&&j>yy)continue;double st=neg?-j:yy-j;long q=st!=st?0:st>1e6?1000000:st<-1e6?-1000000:(long)st;if(q<0)q=max(0L,y+q);u64 sf=7;for(int i=q;i<y;i++)sf=sf*41+P[i]+1;
   u64 jb;double jj=j==0?0:j;if(jj!=jj)jj=1e300;memcpy(&jb,&jj,8);u64 key=(sf*0x100000001B3ull+(Ku?77:K+200))*0xD6E8FEB86659FD93ull^(jb*0xCA5A826395121157ull);key^=key>>29;int h=cell(key,!y);id[n++]=h;t*=hc[h].w/hc[h].q;}
  t+=1;double p=1/t;if((bit?p:1-p)<mp)mp=bit?p:1-p;bits-=log(bit?p:1-p);if(tr)tr->push_back({bit,t,n});for(int k=0;k<n;k++){C&c=hc[id[k]];if(bit)c.q+=cb;else c.w+=cu/t;}b=bit;}
 void F(int nd,int y,double A){const TN&T=TR[nd];int last=-1;for(int l=34;l>0;l--)if(T.c[al[l]]>=0){last=l;break;}
  for(int l=0;;l++){double L=l?l:NAN;int bt=l?T.c[al[l]]>=0:T.w;dec(y,A,L,l,!l,bt);if(bt){if(l){P[y]=al[l];F(T.c[al[l]],y+1,AT?AT[T.c[al[l]]]:nx(A,l));}int m=l<last;dec(y,A,L,(~l)>>ms,false,m);if(!m)return;}if(bits>lim)return;}}
 double run(){gen++;cnt=0;mp=1;bits=0;b=0;F(0,0,A0);return bits/log(142.);}
};
