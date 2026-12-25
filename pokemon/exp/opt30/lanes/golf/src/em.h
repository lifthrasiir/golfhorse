// fast scorer of the logistic template (cells [c0,q0], c0*=1+g/(q+=g*g), g=1/t-b)
#include "m.h"
struct EM{int al[35];static const int HS=1<<18;vector<u64> hk;vector<int> hg;struct C{double w,q;};vector<C> hc;int gen=0;
 // ctx codes: 1,2,3 orders; 10 b/2-y ; 11 -y ; 12 class ; 13 ~y ; 14 order0 ; 15 b/2+~y ; 
 vector<int> ctx={1,2,3,10,11,12,13};vector<int> sh={0,0,0,1,2,4,6};double q0=2,t0=3;int vT=7,ms=3;double cdiv=9;double bits,lim=1e18;int cnt=0;bool b;function<int(int,bool,int)> nx;function<double(int,int)> cj;bool neg=false,cm=false;double cu=2;function<void(C&,double)> up;
 struct D3{int b;double t;int n;};vector<D3>*tr=nullptr;int nl=1<<30;
 EM():hk(HS),hg(HS,0),hc(HS){nx=[this](int A,bool u,int l){return ((3*A)%9)^(int)(l<vT);};ctx={3,12,13,1,11,2};t0=2;cj=[this](int A,int l){return cm?-(l+1.)*cdiv-A:-(l+1.)/cdiv-A;};}
 void set(const string&a){auto v=cps(a);for(int i=0;i<35;i++)al[i]=find(SY.begin(),SY.end(),v[i])-SY.begin();}
 string get(){string r;for(int i=0;i<35;i++)r+=SY[al[i]];return r;}
 inline int cell(u64 k){u32 h=(k*0x9E3779B97F4A7C15ull)>>46;for(;;h=(h+1)&(HS-1)){if(hg[h]!=gen){hg[h]=gen;hk[h]=k;hc[h]={2,2};return h;}if(hk[h]==k)return h;}}
 inline void dec(int y,bool ru,int A,u32 s3,int l,int K,int bit){if(cnt++>=nl){bits=1e99;return;}int id[12],n=ctx.size();double t=t0;static const u32 md[4]={1,36,1296,46656};
  for(int k=0;k<n;k++){int c=ctx[k];double j;u32 sf=0;switch(c){case 11:j=ru?999:-y;break;case 12:j=ru?999:cj(A,l);break;case 13:j=ru?-1:~y;break;default:j=c;if(!ru){int m=neg?min(c,y):(y>=c?c:min(c-y,y));sf=s3%md[min(m,3)];}}
   if(neg&&c>=11&&!ru&&-j<y){int fr=(int)(-j);int m=y-fr;/* X.slice(fr) */ if(m<=3)sf=s3%md[m];else sf=1000000+m*50000+s3;}
   u64 key=((u64)sf*128+(K+40))*(1<<21)+(u64)(long)llround(j*1000+1000000);int h=cell(key);id[k]=h;t*=hc[h].w/hc[h].q;}
  t+=1;double p=1/t;bits-=log(bit?p:1-p);if(tr)tr->push_back({bit,t,n});for(int k=0;k<n;k++){C&c=hc[id[k]];if(bit)c.q+=1;else c.w+=cu/t;}b=bit;}
 void F(int nd,int y,bool ru,int A,bool Au,u32 s3){const TN&T=TR[nd];int last=-1;for(int l=34;l>0;l--)if(T.c[al[l]]>=0){last=l;break;}
  for(int l=0;;l++){int bt=l?T.c[al[l]]>=0:T.w;dec(y,ru,A,s3,l,l,bt);if(bt){if(l)F(T.c[al[l]],y+1,false,nx(A,Au,l),false,(s3*36+al[l]+1)%46656);int m=l<last;dec(y,ru,A,s3,l,(~l)>>ms,m);if(!m)return;}if(bits>lim)return;}}
 double run(){gen++;cnt=0;bits=0;b=0;F(0,0,true,0,true,0);return bits/log(142.);}
};
