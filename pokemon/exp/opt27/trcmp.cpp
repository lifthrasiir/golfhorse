#include "ev27.h"
int main(){load_words();Evaluator E;E.m.alpha=utf8_chars("_oyiaeulrhntdsbkpfgmcwzxvqjé'.-♂ 2♀");E.m.ctx=parse_ctx("u,2,0,1,~,-,3");E.m.digs="861757989";E.build_trie();E.keepTrace=true;E.run();
FILE*f=fopen("/private/tmp/claude-501/s/040547478523/scratchpad/jstr.bin","rb");vector<double>a(200000);size_t n=fread(a.data(),8,a.size(),f)/2;
printf("js %zu cpp %zu\n",n,E.trace.size());int mism=0,bm=0;for(size_t i=0;i<min(n,E.trace.size());i++){if(a[2*i]!=E.trace[i].first)bm++;if(a[2*i+1]!=E.trace[i].second){if(mism<5)printf("%zu %.17g %.17g\n",i,a[2*i+1],E.trace[i].second);mism++;}}printf("mism %d bm %d\n",mism,bm);}
