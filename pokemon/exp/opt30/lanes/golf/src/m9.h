// generic fast evaluator: contexts are numbers j (doubles*? ints), arbitrary weights
#include <bits/stdc++.h>
using namespace std;typedef uint64_t u64;typedef uint32_t u32;
static vector<string> cps(const string&s){vector<string>r;for(size_t i=0;i<s.size();){int n=(s[i]&0x80)==0?1:(s[i]&0xe0)==0xc0?2:3;r.push_back(s.substr(i,n));i+=n;}return r;}
struct TN{int c[35];bool w;};
static vector<TN> TR;static vector<string> SY;
static void loadtrie(){SY=cps("_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2");map<string,int>id;for(int i=0;i<35;i++)id[SY[i]]=i;TN z;memset(z.c,-1,sizeof z.c);z.w=0;TR={z};ifstream f("/home/user/entry2/pokemon/pokemon.txt");string w;while(getline(f,w)){if(w.empty())continue;int n=0;for(auto&c:cps(w)){int k=id.at(c);if(TR[n].c[k]<0){TR.push_back(z);int q=TR.size()-1;TR[n].c[k]=q;}n=TR[n].c[k];}TR[n].w=1;}}
struct M{ // state
  int al[35];int y2=34,ym=29;
  static const int HS=1<<17;vector<u64> hk;vector<int> hg;vector<array<int,2>> hc;int gen=0;double lg[1<<14];
  // model config: ctx tokens: 0..5 order; 100 class; 101 -y;102 ~y ; weights by callback table
  vector<int> ctx;vector<double> w; // default: per index
  function<double(int j,int k,int y)> wf; // if set, overrides
  function<int(int A,bool und,int l)> nx;function<int(int A)> jv; // class transition, class j (int, *1)
  bool guard=true;int vT=7,ms=3;double p0=2,p1=1;
  double bits;double kind[3];int cnt=0,nl=1<<30;
  M():hk(HS),hg(HS,0),hc(HS){lg[0]=-1e9;for(int i=1;i<(1<<14);i++)lg[i]=log(i);for(int i=0;i<35;i++)al[i]=i;ctx={0,2,102,100,1,101,3};for(int k=0;k<7;k++)w.push_back(pow(k,.2)-.8);nx=[this](int A,bool u,int l){return ((3*A)%9)^(int)(l<vT);};jv=[](int A){return A-20;};}
  void set(const string&a){auto v=cps(a);for(int i=0;i<35;i++)al[i]=find(SY.begin(),SY.end(),v[i])-SY.begin();}
  string get(){string r;for(int i=0;i<35;i++)r+=SY[al[i]];return r;}
  inline int cell(u64 k){u32 h=(k*0x9E3779B97F4A7C15ull)>>47;for(;;h=(h+1)&(HS-1)){if(hg[h]!=gen){hg[h]=gen;hk[h]=k;hc[h]={2,1};return h;}if(hk[h]==k)return h;}}
  double wc[16][300];
  inline void dec(int y,bool ru,int A,u32 s3,int K,int b){int id[12],n=0;double t=0;if(cnt++>=nl){bits=1e99;return;}
    for(size_t k=0;k<ctx.size();k++){int c=ctx[k],j,KK=K;u32 sf=0;
      if(c==100)j=ru?999:jv(A);else if(c==101)j=ru?999:-y;else if(c==102)j=~y;else j=c;
      if(j!=999&&j>y&&!ru)continue;
      if(c==100&&j!=999){int a=A;sf=(a&&!ru)?s3%36:0;j=a?-300-a:0;}else if(j>0&&j!=999&&!ru){static const u32 md[4]={1,36,1296,46656};sf=s3%md[min(j,3)];if(j==1&&sf){if((int)sf==y2+1){if(K>=1&&K<=4){sf=0;KK=20+K;}else if(K==-1){sf=0;KK=2;j=-11;}}else if((int)sf==ym+1&&K>=1&&K<=5){sf=0;KK=-K;}}}
      u64 key=((u64)sf*64+(KK+8))*2048+(j+1000);int h=cell(key);id[n++]=h;t+=(c<100||!wf?(wf?wc[k][100+min(j,100)]:w[k]):wc[k][100+(j==999?100:j)])*(lg[hc[h][0]]-lg[hc[h][1]]);}
    double x=b?t:-t;double q=x>30?x:log1p(exp(x));bits+=q;kind[K==0?0:K<0?1:2]+=q;if(tr)tr->push_back({b,t,n});
    for(int i=0;i<n;i++)hc[id[i]][b]+=1+b;}
  struct D3{int b;double t;int n;};vector<D3>*tr=nullptr;double lim=1e18;
  void F(int nd,int y,bool ru,int A,bool Au,u32 s3){const TN&T=TR[nd];int last=-1;for(int l=34;l>0;l--)if(T.c[al[l]]>=0){last=l;break;}
    for(int l=0;;l++){int b=l?T.c[al[l]]>=0:T.w;dec(y,ru,A,s3,l,b);if(b){if(l)F(T.c[al[l]],y+1,false,nx(A,Au,l),false,(s3*36+al[l]+1)%46656);int m=l<last;dec(y,ru,A,s3,(~l)>>ms,m);if(!m)return;}if(bits>lim)return;}}
  void prep(){if(wf)for(size_t k=0;k<ctx.size();k++)for(int j=-100;j<=100;j++)wc[k][100+j]=wf(j,k,0);}
  double run(){gen++;cnt=0;bits=0;kind[0]=kind[1]=kind[2]=0;F(0,0,true,0,true,0);return bits/log(142.);}
};
template<class R>double anneal(M&m,double cur,double secs,R&r,double T0=.8,double T1=.03){auto t0=chrono::steady_clock::now();double best=cur;int ba[35];memcpy(ba,m.al,sizeof ba);const double L=log(142.);
 for(;;){double e=chrono::duration<double>(chrono::steady_clock::now()-t0).count()/secs;if(e>1)break;double T=T0*pow(T1/T0,e);int sv[35];memcpy(sv,m.al,sizeof sv);int a=1+r()%34,b=r()%3?a+(int)(r()%9)-4:1+r()%34;if(b<1||b>34||a==b)continue;if(r()%2)swap(m.al[a],m.al[b]);else{int t=m.al[a];if(a<b)memmove(m.al+a,m.al+a+1,(b-a)*4);else memmove(m.al+b+1,m.al+b,(a-b)*4);m.al[b]=t;}
  double th=cur-T*log((r()+1)/4294967297.);m.lim=th*L;double x=m.run();if(x<th){cur=x;if(x<best)best=x,memcpy(ba,m.al,sizeof ba);}else memcpy(m.al,sv,sizeof sv);}
 m.lim=1e18;memcpy(m.al,ba,sizeof ba);return best;}
