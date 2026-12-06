#include "gsim.h"
int main(){ load_words(); string ORD="oeiauyrlhntspgwcmdkfbvzxqj";
  Sim S; S.ordf=[&](const string&){return ORD;}; S.run("base");
  // static bigram oracle: order by freq of next letter after last letter (global stats from list)
  map<char,map<char,int>> bg; for(auto&w:WORDS){char p='^'; for(char c:w){bg[p][c]++; p=c;}}
  auto byBig=[&](const string&s){char p=s.empty()?'^':s.back(); string o=ORD; stable_sort(o.begin(),o.end(),[&](char x,char y){return bg[p][x]>bg[p][y];}); return o;};
  S.ordf=byBig; S.run("bigram-oracle order, D=pos"); S.keyLetter=1; S.run("bigram-oracle order, D=letter");
  // trie-node oracle: order by subtree size desc? (cheating, upper bound-ish)
  S.keyLetter=0;
  map<string,int> cntp; for(auto&w:WORDS) for(size_t i=1;i<=w.size();i++) cntp[w.substr(0,i)]++;
  S.ordf=[&](const string&s){string o=ORD; stable_sort(o.begin(),o.end(),[&](char x,char y){return cntp[s+x]>cntp[s+y];}); return o;}; S.run("CHEAT node-subtree order D=pos");
}
