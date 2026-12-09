// top-level (depth 0) subtree order: patch build_decisions via env Y0 by reordering the depth-1 subtrees in D
#include "../m/core.h"
#include <random>
static vector<Dec> D0; static vector<vector<int>> seg; // segments per top-level letter ci
int main(int argc,char**argv){ NTH=8; load_words(); string Y; State st=load_state(argv[1],Y); build_decisions(Y);
  double base=eval_state(st,false); printf("base %.3f\n",base);
  // D[0..25] are the root decisions; root decision ci at index ? -- rec processes root ci then recurses immediately.
  // split D into: root decisions and subtrees
  D0=D; vector<int> rootpos; for(int i=0;i<N_DEC;i++) if(D0[i].depth==0) rootpos.push_back(i);
  auto build=[&](const vector<int>&ord){ D.clear(); // keep root decisions in original letter order positions? root decisions all 1: emit root ci then its subtree
    for(int ci:ord){ int a=rootpos[ci], b=ci+1<26?rootpos[ci+1]:N_DEC; for(int i=a;i<b;i++) D.push_back(D0[i]); } };
  // NB: counts are built from D order; ex/vc unchanged (k for root context differs but root cost is tiny)
  mt19937 rng(atoi(argc>2?argv[2]:"1")); vector<int> ord(26); for(int i=0;i<26;i++)ord[i]=i;
  auto ev=[&](){ build(ord); CACHE.cnt.clear(); CACHE.cnt_lru.clear(); CACHE.ly.clear(); CACHE.ly_lru.clear(); return eval_state(st,false); };
  double cur=ev(); printf("identity %.3f\n",cur);
  for(int r=0;r<5;r++){ auto o=ord; shuffle(ord.begin(),ord.end(),rng); printf("random %.3f\n",ev()); ord=o; }
  // hill climb with moves
  for(int it=0;it<400;it++){ auto o=ord; int a=rng()%26,b=rng()%26; int x=ord[a]; ord.erase(ord.begin()+a); ord.insert(ord.begin()+b,x);
    double v=ev(); if(v<cur-1e-6){cur=v; printf("it %d %.3f :",it,cur); for(int c:ord)printf("%c",Y[c]); puts(""); fflush(stdout);} else ord=o; }
}
