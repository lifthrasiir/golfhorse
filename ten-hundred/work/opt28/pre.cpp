#include "gsim.h"
#include <random>
int main(int argc,char**argv){ load_words(); string ORD="oeiauyrlhntspgwcmdkfbvzxqj";
  vector<string> dict; {ifstream f("/usr/share/dict/words"); string w; while(f>>w){ bool ok=w.size()<=7&&w.size()>=2; for(char c:w) if(c<'a'||c>'z') ok=false; if(ok&&!WSET.count(w)) dict.push_back(w);} }
  mt19937 rng(1); shuffle(dict.begin(),dict.end(),rng);
  auto W0=WSET; auto P0=PSET;
  for(int N:{0,100,300,1000}){
    Sim S; S.ordf=[&](const string&){return ORD;};
    // pretrain
    WSET.clear(); PSET.clear(); for(int i=0;i<N;i++){auto&w=dict[i]; WSET.insert(w); for(size_t k=0;k<=w.size();k++) PSET.insert(w.substr(0,k));}
    S.cnt.clear(); S.wid.clear(); S.ds=DS(); if(N) S.dfs("","2"); size_t n0=S.ds.rows.size();
    WSET=W0; PSET=P0; S.dfs("","2");
    DS d2; d2.rows.assign(S.ds.rows.begin()+n0,S.ds.rows.end()); d2.bits.assign(S.ds.bits.begin()+n0,S.ds.bits.end()); d2.bias.assign(d2.rows.size(),0); d2.nk=S.wid.size();
    auto w=fit2(d2); printf("pretrain N=%d cont %.2f q8 %.2f\n",N,loss(d2,w),quant(d2,w,lev8())); fflush(stdout);
  }
}
