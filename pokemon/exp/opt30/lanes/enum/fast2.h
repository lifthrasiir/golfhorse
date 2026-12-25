#include "ev27.h"
#include <map>
#include <random>
#include <chrono>
#include <numeric>
map<string,string> A; string g(const string&k,const string&d){return A.count(k)?A[k]:d;}
// symbols: fixed ids 0..34; alphabet = perm pos->id (pos0 = '_')
struct Fast{
  vector<TNode> tr; // child by symbol id
  vector<int> ctx; // tokens: 0..3, 100=u,101=-L,102=~L
  vector<double> w; int vT=7,uo=20,ms=3; bool root=false;int pr=5;int p0=2,p1=1,i0=1,i1=2;
  int al[35];
  static const int HS=1<<17; vector<uint32_t> hk; vector<int> hg; vector<array<int,2>> hc; int y2=-9,ym=-9;int gen=0;bool geo=false;double kb=0;int kf=0;double ga=.8,gx=-2;
  double lg[1<<16];int um=0,um3=4,um4=16;
  int lim=1<<30,cnt=0;double bits,lo,wd,bias=0; int nd; bool keep=false; vector<pair<int,double>> tw;vector<int> nc; double maxbits=1e18;
  Fast():hk(HS),hg(HS,0),hc(HS){for(int i=1;i<(1<<16);i++)lg[i]=log(i);lg[0]=-1e9;}
  inline int cell(uint32_t k){uint32_t h=(k*2654435761u)>>15;for(;;h=(h+1)&(HS-1)){if(hg[h]!=gen){hg[h]=gen;hk[h]=k;hc[h]={p0,root?pr:p1};return h;}if(hk[h]==k)return h;}}
  // key: suffix(3 syms base 36, sym+1) , K+8 (6 bits), j code
  inline void dec(int L,int u,uint32_t s3,int K,int b){if(cnt>=lim)return;cnt++;root=L<0;int id[10],n=0;double t=kb==0?bias:kf==0?K*kb:kf==1?(K>0?kb*log(K):0):kf==2?kb*log(K+9):kb*K*K*(K>0);
    for(size_t k=0;k<ctx.size();k++){int c=ctx[k];int j,KK=K;uint32_t sf=0;
      if(c==100)j=u<0?99:u-uo;else if(c==101)j=L<0?99:-L;else if(c==102)j=L<0?-1:~L;else{j=c;if(L>=0&&j>L)continue;static const uint32_t md[4]={1,36,1296,46656};sf=s3%md[j];if(j==1&&sf){if((int)sf==y2+1){if(K>=1&&K<=4){sf=0;KK=20+K;}else if(K==-1){sf=0;KK=2;j=-11;}}else if((int)sf==ym+1&&K>=1&&K<=5){sf=0;KK=-K;}}}
      uint32_t key=(sf*48+(KK+8))*160+(j+50);int h=cell(key);id[n++]=h;if(geo)t=(t+lg[hc[h][0]]-lg[hc[h][1]])*(c?ga:gx);else t+=w[k]*(lg[hc[h][0]]-lg[hc[h][1]]);}
    if(keep){tw.push_back({b,t});nc.push_back(n);}
    if(nd<70){nd++;double q=wd/(1+exp(t));if(b)wd=q;else lo+=q,wd-=q;}double x=b?t:-t;bits+=x>30?x:log1p(exp(x));
    for(int i=0;i<n;i++)hc[id[i]][b]+=b?i1:i0;}
  void F(int nd,int L,int u,uint32_t s3){const TNode&T=tr[nd];int last=-1;for(int l=34;l>0;l--)if(T.child[al[l]]>=0){last=l;break;}
    for(int l=0;;l++){int b=l?T.child[al[l]]>=0:T.word;dec(L,u,s3,l,b);if(b){if(l)F(T.child[al[l]],L<0?1:L+1,um==0?(((u<0?0:2*u)&2)|(l<vT)):um==1?(((u<0?0:u)%3*3)^(l<vT)):um==2?(((u<0?0:u*3)%9)^(l<vT)):um==3?(((u<0?0:u)%um3*um3)^(l<vT)):(((u<0?0:u*um3)%um4)^(l<vT)),(s3*36+al[l]+1)%46656);int m=l<last;dec(L,u,s3,~l>>ms,m);if(!m)return;}if(cnt>=lim)return;}}
  double run(){gen++;bits=0;lo=0;wd=1;nd=0;tw.clear();nc.clear();cnt=0;F(0,-1,-1,0);return bits/log(142.);}
};
static void initf(Fast&f,vector<string>&sy){ // symbol ids = order in reference alphabet
  load_words();Evaluator E;sy=utf8_chars("_oyiaeulrhntdsbkpfgmcwzxvqj- .é♂'2♀");E.m.alpha=sy;E.build_trie();f.tr=E.trie;for(int i=0;i<35;i++){if(sy[i]=="2")f.y2=i;if(sy[i]=="-")f.ym=i;}}
static void setal(Fast&f,const vector<string>&sy,const string&a){auto v=utf8_chars(a);for(int i=0;i<35;i++)f.al[i]=find(sy.begin(),sy.end(),v[i])-sy.begin();}
static string getal(const Fast&f,const vector<string>&sy){string r;for(int i=0;i<35;i++)r+=sy[f.al[i]];return r;}
