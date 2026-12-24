#include <algorithm>
#include <mutex>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
// lot2 prog.js maxbytes nt cfg... : base-142 lottery with DP packing (1-3 byte chars); prints hits <= maxbytes
#include "cm.h"
#include <fstream>
#include <sstream>
#include <thread>
#include <atomic>
#include <mutex>
static int enc(const vector<uint8_t>&bits,const vector<double>&Q,double TH,int op,int rk){const int B=142,off=15;static const int tl_[6]={57-1,62-1,63-1,63-1,0,0};
 static thread_local vector<int>L;L.assign(3000,0);int D=0;uint64_t R=5;
 for(size_t j=0;j<bits.size();j++){while((double)R<TH){R*=B;L[D++]=0;}uint64_t y=R*Q[j];y=op?y^rk:y|rk;if(!y||y>=R)return-1;if(bits[j])R=y;else{uint64_t c=y;for(int i=D-1;c&&i>=0;i--){c+=L[i];L[i]=c%B;c/=B;}if(c)return-1;R-=y;}}
 int best=-1;static thread_local vector<int>V,co;
 for(int tl=4;tl>=0;tl--){uint64_t M=1,tv=0,lo=0;for(int i=0;i<tl;i++){M*=B;tv=tv*B+tl_[i];lo=lo*B+L[D-tl+i];}uint64_t add=tv>=lo?tv-lo:M-(lo-tv);if(add>=R)continue;
  V.assign(L.begin(),L.begin()+D);uint64_t c=add;for(int i=D-1;c&&i>=0;i--){c+=V[i];V[i]=c%B;c/=B;}if(c)continue;int n=D-tl;co.assign(2*n+2,1e6);co[0]=0; // co[2k+1]: last char is '*', which '/' must not follow
  for(int k=1;k<=n;k++)for(int w=1;w<=3&&w<=k;w++){int v=0;for(int q=k-1;q>=k-w;q--)v=v*B+V[q]+1;int ch=v-off;if(ch<0||ch>65535||(ch>=0xD800&&ch<0xE000))continue;int p=co[2*(k-w)];if(ch!=47)p=min(p,co[2*(k-w)+1]);int&o=co[2*k+(ch==42)];o=min(o,p+(ch<128?1:ch<2048?2:3));}
  int e=min(co[2*n],co[2*n+1]);if(e<1e6&&(best<0||e<best))best=e;}
 return best;}
int main(int c,char**v){ifstream f(v[1]);stringstream s;s<<f.rdbuf();string P=s.str();int mx=atoi(v[2]),nt=atoi(v[3]);struct J{int lr,wa;double lm,dc;};vector<J>js;int L0=getenv("LR0")?atoi(getenv("LR0")):14,L1=getenv("LR1")?atoi(getenv("LR1")):28;for(int lr=L0;lr<=L1;lr++)for(int wa=4;wa<=7;wa++)for(double lm:{.91,.92,.93,.94})for(double dc:{.91,.92,.93,.94,.95})js.push_back({lr,wa,lm,dc});
 atomic<size_t>I{0};mutex mu;atomic<long>tk{0},okc{0};vector<int>hist(4000);vector<thread>T;for(int t=0;t<nt;t++)T.emplace_back([&]{Model m;for(int i=4;i<c;i++)setkv(m.cfg,v[i]);vector<uint8_t>b;vector<double>Q;size_t i;while((i=I++)<js.size()){m.cfg.lr=js[i].lr;m.cfg.wa=js[i].wa;m.cfg.lm=js[i].lm;m.cfg.dec=js[i].dc;double id=m.run(P,&b,&Q)/log2(142.0);if(id>mx+2.5)continue;
  for(int e=4;e<=7;e++)for(int d=1;d<=9;d++){double th=d*pow(10,e);if(th>1.5e7)continue;for(int op=0;op<2;op++)for(int rk=1;rk<2;rk++){int n=enc(b,Q,th,op,rk);tk++;if(n>0){okc++;lock_guard<mutex>g(mu);hist[n]++;if(n<=mx){printf("HIT %d lr=%d wa=%d lm=%g dec=%g th=%de%d r=%c%d ideal=%.2f\n",n,js[i].lr,js[i].wa,js[i].lm,js[i].dc,d,e,op?'^':'|',rk,id);fflush(stdout);}}}}}});for(auto&t:T)t.join();fprintf(stderr,"tickets %ld encodable %ld :",tk.load(),okc.load());int k=0;for(int i=0;i<4000&&k<8;i++)if(hist[i])fprintf(stderr," %d:%d",i,hist[i]),k++;fprintf(stderr,"\n");}
