#include "gsim.h"
int main(){ load_words(); string ORD="oeiauyrlhntspgwcmdkfbvzxqj";
  Sim S; S.keyLetter=1; S.ordf=[&](const string&){return ORD;}; S.run("base D=letter");
  auto isv=[](char c){return strchr("aeiouy",c)!=0;};
  map<int,map<char,int>> f; for(auto&w:WORDS){int p=2; for(char c:w){f[p][c]++; p=isv(c);} }
  auto mk=[&](int cl){string o=ORD; stable_sort(o.begin(),o.end(),[&](char x,char y){return f[cl][x]>f[cl][y];}); return o;};
  string o0=mk(0),o1=mk(1),o2=mk(2); printf("%s %s %s\n",o0.c_str(),o1.c_str(),o2.c_str());
  auto cls=[&](const string&s){return s.empty()?2:(int)isv(s.back());};
  S.ordf=[&](const string&s){int c=cls(s); return c==0?o0:c==1?o1:o2;}; S.run("CV-class freq orders (3)");
  S.ordf=[&](const string&s){int c=cls(s); return c==1?o1:ORD;}; S.run("after-vowel freq order only");
  S.ordf=[&](const string&s){int c=cls(s); return c==0?o0:ORD;}; S.run("after-cons freq order only");
  string g=ORD; map<char,int> tot; for(auto&w:WORDS)for(char c:w)tot[c]++; stable_sort(g.begin(),g.end(),[&](char x,char y){return tot[x]>tot[y];});
  S.ordf=[&](const string&){return g;}; S.run(("global freq "+g).c_str());
}
